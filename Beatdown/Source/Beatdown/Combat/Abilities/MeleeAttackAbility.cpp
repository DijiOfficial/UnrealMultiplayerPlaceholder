#include "MeleeAttackAbility.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionMoveToActorForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/RootMotionSource.h"
#include "Characters/Player/FighterCharacter.h"
#include "Characters/Player/FighterMovementComponent.h"
#include "Combat/Abilities/AbilityTask_MeleeHitSweep.h"
#include "Combat/Animation/AnimNotifyState_MeleeHitWindow.h"
#include "Combat/Animation/AnimNotifyState_MeleeLungeWindow.h"
#include "Combat/Animation/AnimNotifyState_MeleeTrackingWindow.h"
#include "Combat/CombatFunctionLibrary.h"
#include "Combat/LockOn/LockOnComponent.h"
#include "Combat/LockOn/LockOnTargetComponent.h"
#include "Core/GameTags.h"
#include "Resources/ResourceComponent.h"

UMeleeAttackAbility::UMeleeAttackAbility()
{
	ActivationOwnedTags.AddTag(GameTags::State_Attacking);
	ActivationBlockedTags.AddTag(GameTags::State_Attacking);
}

void UMeleeAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle handle, const FGameplayAbilityActorInfo* actorInfo, const FGameplayAbilityActivationInfo activationInfo, const FGameplayEventData* triggerEventData)
{
	AFighterCharacter* fighterCharacter = GetFighterCharacter();
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (AttackMontage == nullptr || fighterCharacter == nullptr || fighterMovement == nullptr || CommitAbility(handle, actorInfo, activationInfo) == false)
	{
		EndAbility(handle, actorInfo, activationInfo, true, true);
		return;
	}

	AttackTarget = fighterCharacter->GetLockOnComponent()->GetLockedTarget();
	ConfirmedHitActors.Reset();

	fighterMovement->SetMovementInputLocked(true);

	PlayAttackMontage();
	ReadMontageWindows();
	ScheduleWindows();
	ListenForClientHits();
}

void UMeleeAttackAbility::EndAbility(const FGameplayAbilitySpecHandle handle, const FGameplayAbilityActorInfo* actorInfo, const FGameplayAbilityActivationInfo activationInfo, const bool replicateEndAbility, const bool wasCancelled)
{
	StopListeningForClientHits();
	StopHitWindow();

	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement != nullptr)
	{
		fighterMovement->StopTracking();
		fighterMovement->SetMovementInputLocked(false);
	}

	AttackTarget = nullptr;
	ConfirmedHitActors.Reset();

	Super::EndAbility(handle, actorInfo, activationInfo, replicateEndAbility, wasCancelled);
}

void UMeleeAttackAbility::HandleMontageEnded()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UMeleeAttackAbility::StartLunge()
{
	const AFighterCharacter* fighterCharacter = GetFighterCharacter();
	if (fighterCharacter == nullptr || LungeDuration <= 0.0f)
		return;

	const FVector characterLocation = fighterCharacter->GetActorLocation();
	FVector lungeDirection = fighterCharacter->GetActorForwardVector();
	float lungeDistance = UnlockedLungeDistance;

	if (IsValid(AttackTarget))
	{
		const FVector toTarget = (AttackTarget->GetComponentLocation() - characterLocation) * FVector(1.0f, 1.0f, 0.0f);
		const float distanceToStop = toTarget.Size() - LungeStopDistance;
		if (distanceToStop <= 0.0f)
			return;

		if (distanceToStop <= LungeMaxDistance)
		{
			UAbilityTask_ApplyRootMotionMoveToActorForce* moveToTask = UAbilityTask_ApplyRootMotionMoveToActorForce::ApplyRootMotionMoveToActorForce(
				this, NAME_None, AttackTarget->GetOwner(), FVector(LungeStopDistance, 0.0f, 0.0f), ERootMotionMoveToActorTargetOffsetType::AlignFromTargetToSource,
				LungeDuration, nullptr, nullptr, false, MOVE_Walking, true, nullptr, nullptr,
				ERootMotionFinishVelocityMode::SetVelocity, FVector::ZeroVector, 0.0f, false);
			moveToTask->ReadyForActivation();
			return;
		}

		lungeDirection = toTarget.GetSafeNormal();
		lungeDistance = LungeMaxDistance;
	}

	UAbilityTask_ApplyRootMotionConstantForce* constantForceTask = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
		this, NAME_None, lungeDirection, lungeDistance / LungeDuration, LungeDuration, false, nullptr,
		ERootMotionFinishVelocityMode::SetVelocity, FVector::ZeroVector, 0.0f, true);
	constantForceTask->ReadyForActivation();
}

void UMeleeAttackAbility::StartTracking()
{
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement == nullptr)
		return;

	fighterMovement->StartTracking(AttackTarget, TrackingTurnRate);
}

void UMeleeAttackAbility::StopTracking()
{
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement == nullptr)
		return;

	fighterMovement->StopTracking();
}

void UMeleeAttackAbility::StartHitWindow()
{
	AFighterCharacter* fighterCharacter = GetFighterCharacter();
	if (fighterCharacter == nullptr || IsLocallyControlled() == false)
		return;

	HitSweepTask = UAbilityTask_MeleeHitSweep::CreateMeleeHitSweep(this, fighterCharacter->GetMesh(), HitSocketName, HitRadius);
	HitSweepTask->GetOnHitDetected().AddUObject(this, &UMeleeAttackAbility::HandleHitDetected);
	HitSweepTask->ReadyForActivation();
}

void UMeleeAttackAbility::StopHitWindow()
{
	if (HitSweepTask == nullptr) return;

	HitSweepTask->EndTask();
	HitSweepTask = nullptr;
}

void UMeleeAttackAbility::ReadMontageWindows()
{
	LungeStartTime = -1.0f;
	TrackingStartTime = -1.0f;
	HitWindowStartTime = -1.0f;

	const float rateScale = FMath::IsNearlyZero(AttackMontage->RateScale) ? 1.0f : AttackMontage->RateScale;

	for (const FAnimNotifyEvent& notifyEvent : AttackMontage->Notifies)
	{
		const float startTime = notifyEvent.GetTriggerTime() / rateScale;
		const float duration = notifyEvent.GetDuration() / rateScale;

		if (Cast<UAnimNotifyState_MeleeLungeWindow>(notifyEvent.NotifyStateClass) != nullptr)
		{
			LungeStartTime = startTime;
			LungeDuration = duration;
			continue;
		}

		if (Cast<UAnimNotifyState_MeleeTrackingWindow>(notifyEvent.NotifyStateClass) != nullptr)
		{
			TrackingStartTime = startTime;
			TrackingDuration = duration;
			continue;
		}

		const UAnimNotifyState_MeleeHitWindow* hitWindow = Cast<UAnimNotifyState_MeleeHitWindow>(notifyEvent.NotifyStateClass);
		if (hitWindow != nullptr)
		{
			HitWindowStartTime = startTime;
			HitWindowDuration = duration;
			HitSocketName = hitWindow->GetSocketName();
			HitRadius = hitWindow->GetRadius();
		}
	}
}

void UMeleeAttackAbility::ScheduleWindows()
{
	if (LungeStartTime >= 0.0f)
	{
		ScheduleCall(LungeStartTime, GET_FUNCTION_NAME_CHECKED(UMeleeAttackAbility, StartLunge));
	}

	if (TrackingStartTime >= 0.0f)
	{
		ScheduleCall(TrackingStartTime, GET_FUNCTION_NAME_CHECKED(UMeleeAttackAbility, StartTracking));
		ScheduleCall(TrackingStartTime + TrackingDuration, GET_FUNCTION_NAME_CHECKED(UMeleeAttackAbility, StopTracking));
	}

	if (HitWindowStartTime >= 0.0f)
	{
		ScheduleCall(HitWindowStartTime, GET_FUNCTION_NAME_CHECKED(UMeleeAttackAbility, StartHitWindow));
		ScheduleCall(HitWindowStartTime + HitWindowDuration, GET_FUNCTION_NAME_CHECKED(UMeleeAttackAbility, StopHitWindow));
	}
}

void UMeleeAttackAbility::ScheduleCall(const float delay, const FName functionName)
{
	FScriptDelegate scriptDelegate;
	scriptDelegate.BindUFunction(this, functionName);

	UAbilityTask_WaitDelay* waitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, delay);
	waitDelayTask->OnFinish.Add(scriptDelegate);
	waitDelayTask->ReadyForActivation();
}

void UMeleeAttackAbility::PlayAttackMontage()
{
	UAbilityTask_PlayMontageAndWait* montageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, AttackMontage);
	montageTask->OnCompleted.AddDynamic(this, &UMeleeAttackAbility::HandleMontageEnded);
	montageTask->OnBlendOut.AddDynamic(this, &UMeleeAttackAbility::HandleMontageEnded);
	montageTask->OnInterrupted.AddDynamic(this, &UMeleeAttackAbility::HandleMontageEnded);
	montageTask->OnCancelled.AddDynamic(this, &UMeleeAttackAbility::HandleMontageEnded);
	montageTask->ReadyForActivation();
}

void UMeleeAttackAbility::ListenForClientHits()
{
	if (IsLocallyControlled() || GetAvatarActorFromActorInfo()->HasAuthority() == false) return;

	UAbilitySystemComponent* abilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	const FGameplayAbilitySpecHandle specHandle = GetCurrentAbilitySpecHandle();
	const FPredictionKey activationPredictionKey = GetCurrentActivationInfo().GetActivationPredictionKey();

	ClientHitDataHandle = abilitySystemComponent->AbilityTargetDataSetDelegate(specHandle, activationPredictionKey).AddUObject(this, &UMeleeAttackAbility::HandleClientHitData);
	abilitySystemComponent->CallReplicatedTargetDataDelegatesIfSet(specHandle, activationPredictionKey);
}

void UMeleeAttackAbility::StopListeningForClientHits()
{
	if (ClientHitDataHandle.IsValid() == false) return;

	UAbilitySystemComponent* abilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (abilitySystemComponent != nullptr)
	{
		const FGameplayAbilitySpecHandle specHandle = GetCurrentAbilitySpecHandle();
		const FPredictionKey activationPredictionKey = GetCurrentActivationInfo().GetActivationPredictionKey();
		abilitySystemComponent->AbilityTargetDataSetDelegate(specHandle, activationPredictionKey).Remove(ClientHitDataHandle);
		abilitySystemComponent->ConsumeClientReplicatedTargetData(specHandle, activationPredictionKey);
	}

	ClientHitDataHandle.Reset();
}

void UMeleeAttackAbility::HandleHitDetected(const FHitResult& hitResult)
{
	AFighterCharacter* fighterCharacter = GetFighterCharacter();
	AActor* hitActor = hitResult.GetActor();
	if (fighterCharacter == nullptr || CanDamage(hitActor) == false)
		return;

	fighterCharacter->PlayMeleeHitFeedback(hitActor, hitResult.ImpactPoint);

	if (fighterCharacter->HasAuthority())
	{
		ConfirmHit(hitResult);
		return;
	}

	SendHitToServer(hitResult);
}

void UMeleeAttackAbility::SendHitToServer(const FHitResult& hitResult) const
{
	UAbilitySystemComponent* abilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (abilitySystemComponent == nullptr)
		return;

	const FPredictionKey activationPredictionKey = GetCurrentActivationInfo().GetActivationPredictionKey();
	const FGameplayAbilityTargetDataHandle dataHandle(new FGameplayAbilityTargetData_SingleTargetHit(hitResult));

	FScopedPredictionWindow scopedPrediction(abilitySystemComponent, activationPredictionKey);
	abilitySystemComponent->CallServerSetReplicatedTargetData(GetCurrentAbilitySpecHandle(), activationPredictionKey, dataHandle, FGameplayTag(), abilitySystemComponent->ScopedPredictionKey);
}

void UMeleeAttackAbility::HandleClientHitData(const FGameplayAbilityTargetDataHandle& dataHandle, FGameplayTag applicationTag)
{
	UAbilitySystemComponent* abilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (abilitySystemComponent == nullptr)
		return;

	abilitySystemComponent->ConsumeClientReplicatedTargetData(GetCurrentAbilitySpecHandle(), GetCurrentActivationInfo().GetActivationPredictionKey());

	for (int32 dataIndex = 0; dataIndex < dataHandle.Num(); ++dataIndex)
	{
		const FGameplayAbilityTargetData* targetData = dataHandle.Get(dataIndex);
		if (targetData == nullptr || targetData->GetHitResult() == nullptr)
			continue;

		ConfirmHit(*targetData->GetHitResult());
	}
}

void UMeleeAttackAbility::ConfirmHit(const FHitResult& hitResult)
{
	AFighterCharacter* fighterCharacter = GetFighterCharacter();
	AActor* hitActor = hitResult.GetActor();
	if (fighterCharacter == nullptr || CanDamage(hitActor) == false || ConfirmedHitActors.Contains(hitActor))
		return;

	if (FVector::Dist(fighterCharacter->GetActorLocation(), hitActor->GetActorLocation()) > MaxHitDistance)
		return;

	ConfirmedHitActors.Add(hitActor);
	UCombatFunctionLibrary::DealDamage(hitActor, Damage, fighterCharacter);
	fighterCharacter->MulticastMeleeHitFeedback(hitActor, hitResult.ImpactPoint);
}

bool UMeleeAttackAbility::CanDamage(const AActor* actor) const
{
	if (actor == nullptr || actor == GetAvatarActorFromActorInfo())
		return false;

	return UResourceComponent::FindResource(actor, GameTags::Resource_Health) != nullptr;
}

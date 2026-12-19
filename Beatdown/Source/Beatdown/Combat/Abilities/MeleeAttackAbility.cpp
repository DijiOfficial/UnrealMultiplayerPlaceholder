#include "MeleeAttackAbility.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Animation/AnimMontage.h"
#include "MotionWarpingComponent.h"
#include "Characters/Player/FighterCharacter.h"
#include "Characters/Player/FighterMovementComponent.h"
#include "Combat/Abilities/AbilityTask_MeleeHitSweep.h"
#include "Combat/Animation/AnimNotifyState_MeleeComboCancelWindow.h"
#include "Combat/Animation/AnimNotifyState_MeleeHitWindow.h"
#include "Combat/Animation/AnimNotifyState_MeleeTrackingWindow.h"
#include "Combat/Attacks/MeleeAttackData.h"
#include "Combat/Attacks/MovesetData.h"
#include "Combat/CombatFunctionLibrary.h"
#include "Combat/FighterCombatComponent.h"
#include "Combat/LockOn/LockOnComponent.h"
#include "Combat/LockOn/LockOnTargetComponent.h"
#include "Core/GameTags.h"
#include "Resources/ResourceComponent.h"

namespace
{
	const FName FacingWarpTargetName(TEXT("AttackFacing"));
	const FName TargetWarpTargetName(TEXT("AttackTarget"));
}

UMeleeAttackAbility::UMeleeAttackAbility()
{
	bRetriggerInstancedAbility = true;
	ActivationOwnedTags.AddTag(GameTags::State_Attacking);

	FAbilityTriggerData attackTrigger;
	attackTrigger.TriggerTag = GameTags::Event_Attack;
	attackTrigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(attackTrigger);
}

void UMeleeAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle handle, const FGameplayAbilityActorInfo* actorInfo, const FGameplayAbilityActivationInfo activationInfo, const FGameplayEventData* triggerEventData)
{
	AFighterCharacter* fighterCharacter = GetFighterCharacter();
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	Attack = triggerEventData != nullptr ? Cast<const UMeleeAttackData>(triggerEventData->OptionalObject.Get()) : nullptr;
	if (Attack == nullptr || Attack->GetMontage() == nullptr || fighterCharacter == nullptr || fighterMovement == nullptr || IsAttackInMoveset() == false || CommitAbility(handle, actorInfo, activationInfo) == false)
	{
		EndAbility(handle, actorInfo, activationInfo, true, true);
		return;
	}

	AttackTarget = fighterCharacter->GetLockOnComponent()->GetLockedTarget();
	ConfirmedHitActors.Reset();

	UFighterCombatComponent* fighterCombat = GetFighterCombat();
	if (fighterCombat != nullptr && IsLocallyControlled())
	{
		fighterCombat->NotifyAttackStarted(Attack);
		bHasNotifiedAttackStarted = true;
	}

	fighterMovement->SetMovementInputLocked(true);

	SetWarpTargets();
	PlayAttackMontage();
	ReadMontageWindows();
	ScheduleWindows();
	ListenForClientHits();
}

void UMeleeAttackAbility::EndAbility(const FGameplayAbilitySpecHandle handle, const FGameplayAbilityActorInfo* actorInfo, const FGameplayAbilityActivationInfo activationInfo, const bool replicateEndAbility, const bool wasCancelled)
{
	StopListeningForClientHits();
	StopHitWindow();
	ClearWarpTargets();

	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement != nullptr)
	{
		fighterMovement->StopTracking();
		fighterMovement->SetMovementInputLocked(false);
	}

	AttackTarget = nullptr;
	Attack = nullptr;
	ConfirmedHitActors.Reset();

	Super::EndAbility(handle, actorInfo, activationInfo, replicateEndAbility, wasCancelled);

	if (bHasNotifiedAttackStarted == false)
		return;

	bHasNotifiedAttackStarted = false;

	UFighterCombatComponent* fighterCombat = GetFighterCombat();
	if (fighterCombat != nullptr)
	{
		fighterCombat->NotifyAttackEnded(wasCancelled);
	}
}

void UMeleeAttackAbility::HandleMontageEnded()
{
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UMeleeAttackAbility::StartTracking()
{
	UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement == nullptr || Attack == nullptr)
		return;

	fighterMovement->StartTracking(AttackTarget, Attack->GetTrackingTurnRate());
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

void UMeleeAttackAbility::OpenComboCancelWindow()
{
	UFighterCombatComponent* fighterCombat = GetFighterCombat();
	if (fighterCombat == nullptr)
		return;

	fighterCombat->NotifyComboCancelWindowOpened();
}

void UMeleeAttackAbility::CloseComboCancelWindow()
{
	UFighterCombatComponent* fighterCombat = GetFighterCombat();
	if (fighterCombat == nullptr)
		return;

	fighterCombat->NotifyComboCancelWindowClosed();
}

void UMeleeAttackAbility::SetWarpTargets() const
{
	const AFighterCharacter* fighterCharacter = GetFighterCharacter();
	const UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterCharacter == nullptr || fighterMovement == nullptr || Attack == nullptr)
		return;

	UMotionWarpingComponent* motionWarping = fighterCharacter->GetMotionWarpingComponent();
	if (motionWarping == nullptr)
		return;

	motionWarping->RemoveWarpTarget(TargetWarpTargetName);

	const FVector characterLocation = fighterCharacter->GetActorLocation();
	FVector facingDirection = fighterCharacter->GetActorForwardVector().GetSafeNormal2D();
	const FVector inputDirection = fighterMovement->GetCurrentAcceleration().GetSafeNormal2D();
	if (inputDirection.IsNearlyZero() == false)
	{
		facingDirection = inputDirection;
	}

	if (IsValid(AttackTarget))
	{
		const FVector toTarget = (AttackTarget->GetComponentLocation() - characterLocation) * FVector(1.0f, 1.0f, 0.0f);
		const float targetDistance = toTarget.Size();
		if (FMath::IsNearlyZero(targetDistance) == false)
		{
			facingDirection = toTarget / targetDistance;

			if (targetDistance <= Attack->GetWarpMaxDistance())
			{
				const float travelDistance = FMath::Max(targetDistance - Attack->GetWarpStopDistance(), 0.0f);
				motionWarping->AddOrUpdateWarpTargetFromLocationAndRotation(TargetWarpTargetName, characterLocation + facingDirection * travelDistance, facingDirection.Rotation());
			}
		}
	}

	motionWarping->AddOrUpdateWarpTargetFromLocationAndRotation(FacingWarpTargetName, characterLocation, facingDirection.Rotation());
}

void UMeleeAttackAbility::ClearWarpTargets() const
{
	const AFighterCharacter* fighterCharacter = GetFighterCharacter();
	if (fighterCharacter == nullptr)
		return;

	UMotionWarpingComponent* motionWarping = fighterCharacter->GetMotionWarpingComponent();
	if (motionWarping == nullptr)
		return;

	motionWarping->RemoveWarpTarget(FacingWarpTargetName);
	motionWarping->RemoveWarpTarget(TargetWarpTargetName);
}

void UMeleeAttackAbility::ReadMontageWindows()
{
	TrackingStartTime = -1.0f;
	HitWindowStartTime = -1.0f;
	ComboCancelWindowStartTime = -1.0f;

	const UAnimMontage* attackMontage = Attack->GetMontage();
	const float rateScale = FMath::IsNearlyZero(attackMontage->RateScale) ? 1.0f : attackMontage->RateScale;

	for (const FAnimNotifyEvent& notifyEvent : attackMontage->Notifies)
	{
		const float startTime = notifyEvent.GetTriggerTime() / rateScale;
		const float duration = notifyEvent.GetDuration() / rateScale;

		if (Cast<UAnimNotifyState_MeleeTrackingWindow>(notifyEvent.NotifyStateClass) != nullptr)
		{
			TrackingStartTime = startTime;
			TrackingDuration = duration;
			continue;
		}

		if (Cast<UAnimNotifyState_MeleeComboCancelWindow>(notifyEvent.NotifyStateClass) != nullptr)
		{
			ComboCancelWindowStartTime = startTime;
			ComboCancelWindowDuration = duration;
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

	if (ComboCancelWindowStartTime >= 0.0f && Attack->GetNextAttack() != nullptr && bHasNotifiedAttackStarted)
	{
		ScheduleCall(ComboCancelWindowStartTime, GET_FUNCTION_NAME_CHECKED(UMeleeAttackAbility, OpenComboCancelWindow));
		ScheduleCall(ComboCancelWindowStartTime + ComboCancelWindowDuration, GET_FUNCTION_NAME_CHECKED(UMeleeAttackAbility, CloseComboCancelWindow));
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
	UAbilityTask_PlayMontageAndWait* montageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Attack->GetMontage());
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

	if (Attack == nullptr || FVector::Dist(fighterCharacter->GetActorLocation(), hitActor->GetActorLocation()) > Attack->GetMaxHitDistance())
		return;

	ConfirmedHitActors.Add(hitActor);
	UCombatFunctionLibrary::DealDamage(hitActor, Attack->GetDamage(), fighterCharacter);
	fighterCharacter->MulticastMeleeHitFeedback(hitActor, hitResult.ImpactPoint);
}

bool UMeleeAttackAbility::CanDamage(const AActor* actor) const
{
	if (actor == nullptr || actor == GetAvatarActorFromActorInfo())
		return false;

	return UResourceComponent::FindResource(actor, GameTags::Resource_Health) != nullptr;
}

bool UMeleeAttackAbility::IsAttackInMoveset() const
{
	const UFighterCombatComponent* fighterCombat = GetFighterCombat();
	if (fighterCombat == nullptr || fighterCombat->GetMoveset() == nullptr)
		return false;

	return fighterCombat->GetMoveset()->ContainsAttack(Attack);
}


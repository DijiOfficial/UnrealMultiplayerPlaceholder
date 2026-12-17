#include "LockOnComponent.h"

#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Combat/LockOn/LockOnTargetComponent.h"
#include "Combat/LockOn/LockOnTargetSubsystem.h"

ULockOnComponent::ULockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	SetIsReplicatedByDefault(true);
}

void ULockOnComponent::TickComponent(const float deltaTime, const ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	if (ShouldBreakLock(deltaTime))
	{
		SetTarget(nullptr);
		return;
	}

	UpdateControlRotation(deltaTime);
}

void ULockOnComponent::ToggleLockOn()
{
	if (IsLocallyControlled() == false) return;

	if (IsLockedOn())
	{
		SetTarget(nullptr);
		return;
	}

	SetTarget(FindBestTarget());
}

void ULockOnComponent::SwitchTarget(const float direction)
{
	const float inputStrength = FMath::Abs(direction);
	if (inputStrength < SwitchInputResetThreshold)
	{
		bIsSwitchInputArmed = true;
		return;
	}

	if (bIsSwitchInputArmed == false || inputStrength < SwitchInputThreshold)
		return;

	if (IsLockedOn() == false || IsLocallyControlled() == false)
		return;

	bIsSwitchInputArmed = false;

	ULockOnTargetComponent* switchTarget = FindSwitchTarget(direction);
	if (switchTarget == nullptr)
		return;

	SetTarget(switchTarget);
}

void ULockOnComponent::ServerSetTarget_Implementation(AActor* targetActor)
{
	if (targetActor == nullptr)
	{
		ApplyTarget(nullptr);
		return;
	}

	ULockOnTargetComponent* target = targetActor->FindComponentByClass<ULockOnTargetComponent>();
	if (IsValidTarget(target, BreakDistance) == false)
	{
		ApplyTarget(nullptr);
		return;
	}

	ApplyTarget(target);
}

void ULockOnComponent::SetTarget(ULockOnTargetComponent* newTarget)
{
	if (LockedTarget == newTarget) return;

	ApplyTarget(newTarget);

	if (GetOwner()->HasAuthority())
		return;

	ServerSetTarget(newTarget != nullptr ? newTarget->GetOwner() : nullptr);
}

void ULockOnComponent::ApplyTarget(ULockOnTargetComponent* newTarget)
{
	if (LockedTarget == newTarget) return;

	LockedTarget = newTarget;
	LostSightTime = 0.0f;
	SetComponentTickEnabled(LockedTarget != nullptr && IsLocallyControlled());

	OnTargetChanged.Broadcast(LockedTarget);
}

bool ULockOnComponent::ShouldBreakLock(const float deltaTime)
{
	if (IsValidTarget(LockedTarget, BreakDistance) == false)
		return true;

	if (HasLineOfSight(LockedTarget))
	{
		LostSightTime = 0.0f;
		return false;
	}

	LostSightTime += deltaTime;
	return LostSightTime > LostSightGraceTime;
}

void ULockOnComponent::UpdateControlRotation(const float deltaTime) const
{
	const APawn* ownerPawn = GetOwnerPawn();
	if (ownerPawn == nullptr)
		return;

	AController* controller = ownerPawn->GetController();
	if (controller == nullptr)
		return;

	const FVector toTarget = LockedTarget->GetComponentLocation() - ownerPawn->GetActorLocation();
	FRotator desiredRotation = toTarget.Rotation();
	desiredRotation.Pitch += CameraPitchOffset;
	desiredRotation.Roll = 0.0f;

	const FRotator newRotation = FMath::RInterpTo(controller->GetControlRotation(), desiredRotation, deltaTime, CameraInterpSpeed);
	controller->SetControlRotation(newRotation);
}

ULockOnTargetComponent* ULockOnComponent::FindBestTarget() const
{
	const APawn* ownerPawn = GetOwnerPawn();
	if (ownerPawn == nullptr)
		return nullptr;

	const AController* controller = ownerPawn->GetController();
	if (controller == nullptr)
		return nullptr;

	const ULockOnTargetSubsystem* lockOnTargetSubsystem = GetWorld()->GetSubsystem<ULockOnTargetSubsystem>();
	if (lockOnTargetSubsystem == nullptr)
		return nullptr;

	FVector viewLocation = FVector::ZeroVector;
	FRotator viewRotation = FRotator::ZeroRotator;
	controller->GetPlayerViewPoint(viewLocation, viewRotation);
	const FVector viewDirection = viewRotation.Vector();

	ULockOnTargetComponent* bestTarget = nullptr;
	float bestScore = TNumericLimits<float>::Max();

	for (ULockOnTargetComponent* target : lockOnTargetSubsystem->GetTargets())
	{
		if (IsValidTarget(target, LockOnDistance) == false)
			continue;

		const FVector toTarget = target->GetComponentLocation() - viewLocation;
		const float angle = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(viewDirection, toTarget.GetSafeNormal())));
		if (angle > MaxSearchAngle)
			continue;

		if (HasLineOfSight(target) == false)
			continue;

		const float distance = FVector::Dist(ownerPawn->GetActorLocation(), target->GetComponentLocation());
		const float score = angle + distance / LockOnDistance * DistanceScoreWeight;
		if (score < bestScore)
		{
			bestScore = score;
			bestTarget = target;
		}
	}

	return bestTarget;
}

ULockOnTargetComponent* ULockOnComponent::FindSwitchTarget(const float direction) const
{
	const APawn* ownerPawn = GetOwnerPawn();
	if (ownerPawn == nullptr)
		return nullptr;

	const ULockOnTargetSubsystem* lockOnTargetSubsystem = GetWorld()->GetSubsystem<ULockOnTargetSubsystem>();
	if (lockOnTargetSubsystem == nullptr)
		return nullptr;

	const FVector ownerLocation = ownerPawn->GetActorLocation();
	const float currentYaw = (LockedTarget->GetComponentLocation() - ownerLocation).Rotation().Yaw;

	ULockOnTargetComponent* bestTarget = nullptr;
	float bestYawDelta = TNumericLimits<float>::Max();

	for (ULockOnTargetComponent* target : lockOnTargetSubsystem->GetTargets())
	{
		if (target == LockedTarget || IsValidTarget(target, LockOnDistance) == false)
			continue;

		const float targetYaw = (target->GetComponentLocation() - ownerLocation).Rotation().Yaw;
		const float yawDelta = FRotator::NormalizeAxis(targetYaw - currentYaw);
		if (yawDelta * direction <= 0.0f)
			continue;

		if (HasLineOfSight(target) == false)
			continue;

		const float absoluteYawDelta = FMath::Abs(yawDelta);
		if (absoluteYawDelta < bestYawDelta)
		{
			bestYawDelta = absoluteYawDelta;
			bestTarget = target;
		}
	}

	return bestTarget;
}

bool ULockOnComponent::IsValidTarget(const ULockOnTargetComponent* target, const float maxDistance) const
{
	if (IsValid(target) == false || target->IsTargetable() == false || target->GetOwner() == GetOwner())
		return false;

	return FVector::Dist(GetOwner()->GetActorLocation(), target->GetComponentLocation()) <= maxDistance;
}

bool ULockOnComponent::HasLineOfSight(const ULockOnTargetComponent* target) const
{
	FCollisionQueryParams queryParams(SCENE_QUERY_STAT(LockOnLineOfSight), false);
	queryParams.AddIgnoredActor(GetOwner());
	queryParams.AddIgnoredActor(target->GetOwner());

	const bool isBlocked = GetWorld()->LineTraceTestByChannel(GetOwner()->GetActorLocation(), target->GetComponentLocation(), ECC_Visibility, queryParams);
	return isBlocked == false;
}

bool ULockOnComponent::IsLocallyControlled() const
{
	const APawn* ownerPawn = GetOwnerPawn();
	if (ownerPawn == nullptr)
		return false;

	return ownerPawn->IsLocallyControlled();
}

APawn* ULockOnComponent::GetOwnerPawn() const
{
	return Cast<APawn>(GetOwner());
}

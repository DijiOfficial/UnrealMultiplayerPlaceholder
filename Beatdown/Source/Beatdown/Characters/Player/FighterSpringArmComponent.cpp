#include "FighterSpringArmComponent.h"

#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Characters/Player/FighterMovementComponent.h"

UFighterSpringArmComponent::UFighterSpringArmComponent()
{
	bEnableCameraLag = false;
}

void UFighterSpringArmComponent::BeginPlay()
{
	Super::BeginPlay();

	BaseTargetOffset = TargetOffset;
}

void UFighterSpringArmComponent::TickComponent(const float deltaTime, const ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	UpdateAutoRotation(deltaTime);

	Super::TickComponent(deltaTime, tickType, thisTickFunction);
}

void UFighterSpringArmComponent::SetAutoRotateBlocked(const bool isAutoRotateBlocked)
{
	bIsAutoRotateBlocked = isAutoRotateBlocked;
	TimeSinceCameraInput = 0.0f;
}

void UFighterSpringArmComponent::UpdateDesiredArmLocation(const bool doTrace, const bool doLocationLag, const bool doRotationLag, const float deltaTime)
{
	UpdateTrailOffset(deltaTime);

	Super::UpdateDesiredArmLocation(doTrace, doLocationLag, doRotationLag, deltaTime);
}

void UFighterSpringArmComponent::UpdateTrailOffset(const float deltaTime)
{
	const APawn* ownerPawn = GetOwnerPawn();
	if (ownerPawn == nullptr)
		return;

	const FVector velocity = ownerPawn->GetVelocity() * FVector(1.0f, 1.0f, 0.0f);
	const FVector fullTrailOffset = -velocity.GetSafeNormal() * GetTargetTrailDistance(velocity.Size());

	const FRotationMatrix cameraYawMatrix(FRotator(0.0f, GetTargetRotation().Yaw, 0.0f));
	const FVector cameraForward = cameraYawMatrix.GetUnitAxis(EAxis::X);
	const FVector cameraRight = cameraYawMatrix.GetUnitAxis(EAxis::Y);
	const FVector targetTrailOffset = cameraRight * FVector::DotProduct(fullTrailOffset, cameraRight)
		+ cameraForward * FVector::DotProduct(fullTrailOffset, cameraForward) * TrailDepthScale;

	FMath::CriticallyDampedSmoothing(TrailOffset, TrailOffsetRate, targetTrailOffset, FVector::ZeroVector, deltaTime, TrailSmoothingTime);
	TargetOffset = BaseTargetOffset + TrailOffset;
}

void UFighterSpringArmComponent::UpdateAutoRotation(const float deltaTime)
{
	const APawn* ownerPawn = GetOwnerPawn();
	if (ownerPawn == nullptr || ownerPawn->IsLocallyControlled() == false)
		return;

	TimeSinceCameraInput += deltaTime;
	if (bAutoRotateEnabled == false || bIsAutoRotateBlocked || TimeSinceCameraInput < AutoRotateDelay)
		return;

	AController* controller = ownerPawn->GetController();
	const UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (controller == nullptr || fighterMovement == nullptr || fighterMovement->IsFalling())
		return;

	const FVector velocity = ownerPawn->GetVelocity() * FVector(1.0f, 1.0f, 0.0f);
	const float speed = velocity.Size();
	if (FMath::IsNearlyZero(speed))
		return;

	const float speedFactor = FMath::Clamp(speed / FMath::Max(fighterMovement->GetRunSpeed(), 1.0f), 0.0f, 1.0f);
	const FRotator controlRotation = controller->GetControlRotation();
	const FVector cameraRight = FRotationMatrix(FRotator(0.0f, controlRotation.Yaw, 0.0f)).GetUnitAxis(EAxis::Y);
	const float sidewaysFactor = FMath::Abs(FVector::DotProduct(velocity / speed, cameraRight));

	const float yawStep = AutoRotateSpeed * sidewaysFactor * speedFactor * deltaTime;
	const float newYaw = FMath::FixedTurn(controlRotation.Yaw, velocity.Rotation().Yaw, yawStep);

	float newPitch = controlRotation.Pitch;
	if (bAutoPitchEnabled)
	{
		const float pitchStep = PitchSettleSpeed * speedFactor * deltaTime;
		newPitch = FMath::FixedTurn(FRotator::NormalizeAxis(controlRotation.Pitch), DefaultPitch, pitchStep);
	}

	controller->SetControlRotation(FRotator(newPitch, newYaw, controlRotation.Roll));
}

float UFighterSpringArmComponent::GetTargetTrailDistance(const float speed) const
{
	const UFighterMovementComponent* fighterMovement = GetFighterMovement();
	if (fighterMovement == nullptr || fighterMovement->MaxWalkSpeed <= 0.0f)
		return 0.0f;

	const float walkSpeed = fighterMovement->MaxWalkSpeed;
	const float runSpeed = fighterMovement->GetRunSpeed();
	if (speed <= walkSpeed || runSpeed <= walkSpeed)
		return FMath::GetMappedRangeValueClamped(FVector2D(0.0f, walkSpeed), FVector2D(0.0f, TrailDistanceWalking), speed);

	return FMath::GetMappedRangeValueClamped(FVector2D(walkSpeed, runSpeed), FVector2D(TrailDistanceWalking, TrailDistanceRunning), speed);
}

APawn* UFighterSpringArmComponent::GetOwnerPawn() const
{
	return Cast<APawn>(GetOwner());
}

const UFighterMovementComponent* UFighterSpringArmComponent::GetFighterMovement() const
{
	const APawn* ownerPawn = GetOwnerPawn();
	if (ownerPawn == nullptr)
		return nullptr;

	return Cast<UFighterMovementComponent>(ownerPawn->GetMovementComponent());
}

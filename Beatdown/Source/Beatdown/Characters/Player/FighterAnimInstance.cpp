#include "FighterAnimInstance.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void UFighterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	CacheMovementComponent();
}

void UFighterAnimInstance::NativeUpdateAnimation(const float deltaSeconds)
{
	Super::NativeUpdateAnimation(deltaSeconds);

	if (MovementComponent == nullptr)
	{
		CacheMovementComponent();
	}

	if (MovementComponent == nullptr)
		return;

	const FVector velocity = MovementComponent->Velocity;
	GroundSpeed = velocity.Size2D();
	VerticalSpeed = velocity.Z;
	bIsMoving = GroundSpeed > MovingSpeedThreshold;
	bIsFalling = MovementComponent->IsFalling();
	Direction = CalculateDirection(velocity);
}

float UFighterAnimInstance::CalculateDirection(const FVector& velocity) const
{
	if (bIsMoving == false || MovementComponent->UpdatedComponent == nullptr)
		return 0.0f;

	const FVector localVelocity = MovementComponent->UpdatedComponent->GetComponentRotation().UnrotateVector(velocity);
	return FMath::RadiansToDegrees(FMath::Atan2(localVelocity.Y, localVelocity.X));
}

void UFighterAnimInstance::CacheMovementComponent()
{
	const ACharacter* character = Cast<ACharacter>(TryGetPawnOwner());
	if (character == nullptr)
		return;

	MovementComponent = character->GetCharacterMovement();
}

#include "FighterMovementComponent.h"

#include "GameFramework/Character.h"

class FSavedMove_Fighter : public FSavedMove_Character
{
public:
	virtual void Clear() override
	{
		FSavedMove_Character::Clear();

		bSavedWantsToRun = false;
	}

	virtual uint8 GetCompressedFlags() const override
	{
		uint8 flags = FSavedMove_Character::GetCompressedFlags();
		if (bSavedWantsToRun)
		{
			flags |= FLAG_Custom_0;
		}

		return flags;
	}

	virtual bool CanCombineWith(const FSavedMovePtr& newMove, ACharacter* character, const float maxDelta) const override
	{
		const FSavedMove_Fighter* newFighterMove = static_cast<const FSavedMove_Fighter*>(newMove.Get());
		if (bSavedWantsToRun != newFighterMove->bSavedWantsToRun)
			return false;

		return FSavedMove_Character::CanCombineWith(newMove, character, maxDelta);
	}

	virtual void SetMoveFor(ACharacter* character, const float inDeltaTime, const FVector& newAccel, FNetworkPredictionData_Client_Character& clientData) override
	{
		FSavedMove_Character::SetMoveFor(character, inDeltaTime, newAccel, clientData);

		const UFighterMovementComponent* fighterMovement = Cast<UFighterMovementComponent>(character->GetCharacterMovement());
		if (fighterMovement == nullptr)
			return;

		bSavedWantsToRun = fighterMovement->GetWantsToRun();
	}

	virtual void PrepMoveFor(ACharacter* character) override
	{
		FSavedMove_Character::PrepMoveFor(character);

		UFighterMovementComponent* fighterMovement = Cast<UFighterMovementComponent>(character->GetCharacterMovement());
		if (fighterMovement == nullptr)
			return;

		fighterMovement->SetWantsToRun(bSavedWantsToRun);
	}

private:
	bool bSavedWantsToRun = false;
};

class FNetworkPredictionData_Client_Fighter : public FNetworkPredictionData_Client_Character
{
public:
	explicit FNetworkPredictionData_Client_Fighter(const UCharacterMovementComponent& clientMovement)
		: FNetworkPredictionData_Client_Character(clientMovement)
	{
	}

	virtual FSavedMovePtr AllocateNewMove() override
	{
		return FSavedMovePtr(new FSavedMove_Fighter());
	}
};

UFighterMovementComponent::UFighterMovementComponent()
{
	MaxWalkSpeed = 300.0f;
	bAllowPhysicsRotationDuringAnimRootMotion = true;
}

float UFighterMovementComponent::GetMaxSpeed() const
{
	if (bWantsToRun && (IsMovingOnGround() || IsFalling()))
		return RunSpeed;

	return Super::GetMaxSpeed();
}

void UFighterMovementComponent::UpdateFromCompressedFlags(const uint8 flags)
{
	Super::UpdateFromCompressedFlags(flags);

	bWantsToRun = (flags & FSavedMove_Character::FLAG_Custom_0) != 0;
}

void UFighterMovementComponent::PhysicsRotation(const float deltaTime)
{
	if (bIsMovementInputLocked)
	{
		UpdateTrackingRotation(deltaTime);
		return;
	}

	const bool shouldStrafe = ShouldStrafe();
	bOrientRotationToMovement = shouldStrafe == false;
	bUseControllerDesiredRotation = shouldStrafe;

	Super::PhysicsRotation(deltaTime);
}

void UFighterMovementComponent::CalcVelocity(const float deltaTime, const float friction, const bool fluid, const float brakingDeceleration)
{
	if (bIsMovementInputLocked == false)
	{
		Super::CalcVelocity(deltaTime, friction, fluid, brakingDeceleration);
		return;
	}

	const FVector inputAcceleration = Acceleration;
	Acceleration = FVector::ZeroVector;
	Super::CalcVelocity(deltaTime, friction, fluid, brakingDeceleration);
	Acceleration = inputAcceleration;
}

void UFighterMovementComponent::StartTracking(USceneComponent* trackingTarget, const float trackingTurnRate)
{
	TrackingTarget = trackingTarget;
	TrackingTurnRate = trackingTurnRate;
	bIsTracking = true;
}

void UFighterMovementComponent::StopTracking()
{
	TrackingTarget = nullptr;
	TrackingTurnRate = 0.0f;
	bIsTracking = false;
}

void UFighterMovementComponent::UpdateTrackingRotation(const float deltaTime)
{
	if (bIsTracking == false || UpdatedComponent == nullptr) return;

	FVector desiredDirection = Acceleration;
	if (IsValid(TrackingTarget))
	{
		desiredDirection = TrackingTarget->GetComponentLocation() - UpdatedComponent->GetComponentLocation();
	}

	desiredDirection.Z = 0.0f;
	if (desiredDirection.IsNearlyZero())
		return;

	const FRotator currentRotation = UpdatedComponent->GetComponentRotation();
	const float newYaw = FMath::FixedTurn(currentRotation.Yaw, desiredDirection.Rotation().Yaw, TrackingTurnRate * deltaTime);

	MoveUpdatedComponent(FVector::ZeroVector, FRotator(0.0f, newYaw, 0.0f), false);
}

FNetworkPredictionData_Client* UFighterMovementComponent::GetPredictionData_Client() const
{
	if (ClientPredictionData == nullptr)
	{
		UFighterMovementComponent* mutableThis = const_cast<UFighterMovementComponent*>(this);
		mutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Fighter(*this);
	}

	return ClientPredictionData;
}

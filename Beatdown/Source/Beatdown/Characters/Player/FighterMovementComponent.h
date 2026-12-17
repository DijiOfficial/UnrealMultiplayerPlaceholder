#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FighterMovementComponent.generated.h"

UCLASS()
class UFighterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UFighterMovementComponent();

	virtual float GetMaxSpeed() const override;
	virtual void UpdateFromCompressedFlags(const uint8 flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void PhysicsRotation(const float deltaTime) override;
	virtual void CalcVelocity(const float deltaTime, const float friction, const bool fluid, const float brakingDeceleration) override;

	void SetWantsToRun(const bool wantsToRun) { bWantsToRun = wantsToRun; }
	bool GetWantsToRun() const { return bWantsToRun; }

	void SetWantsToStrafe(const bool wantsToStrafe) { bWantsToStrafe = wantsToStrafe; }
	bool ShouldStrafe() const { return bWantsToStrafe && bWantsToRun == false; }

	void SetMovementInputLocked(const bool isMovementInputLocked) { bIsMovementInputLocked = isMovementInputLocked; }
	bool IsMovementInputLocked() const { return bIsMovementInputLocked; }

	float GetRunSpeed() const { return RunSpeed; }

	void StartTracking(USceneComponent* trackingTarget, const float trackingTurnRate);
	void StopTracking();

private:
	void UpdateTrackingRotation(const float deltaTime);

	UPROPERTY(EditDefaultsOnly, Category="Fighter|Movement", meta=(ClampMin="0.0", Units="cm/s"))
	float RunSpeed = 600.0f;

	bool bWantsToRun = false;
	bool bWantsToStrafe = false;
	bool bIsMovementInputLocked = false;
	bool bIsTracking = false;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> TrackingTarget = nullptr;

	float TrackingTurnRate = 0.0f;
};

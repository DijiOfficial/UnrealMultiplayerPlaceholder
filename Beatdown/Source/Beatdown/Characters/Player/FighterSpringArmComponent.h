#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SpringArmComponent.h"
#include "FighterSpringArmComponent.generated.h"

class APawn;
class UFighterMovementComponent;

UCLASS(ClassGroup=(Camera), meta=(BlueprintSpawnableComponent))
class UFighterSpringArmComponent : public USpringArmComponent
{
	GENERATED_BODY()

public:
	UFighterSpringArmComponent();

	virtual void TickComponent(const float deltaTime, const ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	void NotifyCameraInput() { TimeSinceCameraInput = 0.0f; }
	void SetAutoRotateBlocked(const bool isAutoRotateBlocked);

protected:
	virtual void BeginPlay() override;
	virtual void UpdateDesiredArmLocation(const bool doTrace, const bool doLocationLag, const bool doRotationLag, const float deltaTime) override;

private:
	void UpdateTrailOffset(const float deltaTime);
	void UpdateAutoRotation(const float deltaTime);
	float GetTargetTrailDistance(const float speed) const;
	APawn* GetOwnerPawn() const;
	const UFighterMovementComponent* GetFighterMovement() const;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Trail", meta=(ClampMin="0.0", Units="cm"))
	float TrailDistanceWalking = 60.0f;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Trail", meta=(ClampMin="0.0", Units="cm"))
	float TrailDistanceRunning = 150.0f;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Trail", meta=(ClampMin="0.0", ClampMax="1.0"))
	float TrailDepthScale = 0.35f;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Trail", meta=(ClampMin="0.0", Units="s"))
	float TrailSmoothingTime = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Auto Rotate")
	bool bAutoRotateEnabled = true;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Auto Rotate", meta=(ClampMin="0.0", Units="s"))
	float AutoRotateDelay = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Auto Rotate", meta=(ClampMin="0.0", Units="deg"))
	float AutoRotateSpeed = 90.0f;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Auto Rotate")
	bool bAutoPitchEnabled = false;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Auto Rotate", meta=(ClampMin="-89.0", ClampMax="89.0", Units="deg"))
	float DefaultPitch = -10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Fighter Camera|Auto Rotate", meta=(ClampMin="0.0", Units="deg"))
	float PitchSettleSpeed = 30.0f;

	FVector BaseTargetOffset = FVector::ZeroVector;
	FVector TrailOffset = FVector::ZeroVector;
	FVector TrailOffsetRate = FVector::ZeroVector;
	float TimeSinceCameraInput = 0.0f;
	bool bIsAutoRotateBlocked = false;
};

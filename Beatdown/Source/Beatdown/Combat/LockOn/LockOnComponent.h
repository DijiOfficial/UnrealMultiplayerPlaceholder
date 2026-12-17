#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LockOnComponent.generated.h"

class APawn;
class ULockOnTargetComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLockOnTargetChanged, ULockOnTargetComponent*, newTarget);

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class ULockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULockOnComponent();

	virtual void TickComponent(const float deltaTime, const ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category="Combat|Lock On")
	void ToggleLockOn();

	UFUNCTION(BlueprintCallable, Category="Combat|Lock On")
	void SwitchTarget(const float direction);

	UFUNCTION(BlueprintPure, Category="Combat|Lock On")
	bool IsLockedOn() const { return LockedTarget != nullptr; }

	UFUNCTION(BlueprintPure, Category="Combat|Lock On")
	ULockOnTargetComponent* GetLockedTarget() const { return LockedTarget; }

	FOnLockOnTargetChanged& GetOnTargetChanged() { return OnTargetChanged; }

private:
	UFUNCTION(Server, Reliable)
	void ServerSetTarget(AActor* targetActor);

	void SetTarget(ULockOnTargetComponent* newTarget);
	void ApplyTarget(ULockOnTargetComponent* newTarget);
	bool ShouldBreakLock(const float deltaTime);
	void UpdateControlRotation(const float deltaTime) const;

	ULockOnTargetComponent* FindBestTarget() const;
	ULockOnTargetComponent* FindSwitchTarget(const float direction) const;
	bool IsValidTarget(const ULockOnTargetComponent* target, const float maxDistance) const;
	bool HasLineOfSight(const ULockOnTargetComponent* target) const;
	bool IsLocallyControlled() const;
	APawn* GetOwnerPawn() const;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On", meta=(ClampMin="0.0", Units="cm"))
	float LockOnDistance = 1500.0f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On", meta=(ClampMin="0.0", Units="cm"))
	float BreakDistance = 2000.0f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On", meta=(ClampMin="0.0", ClampMax="180.0", Units="deg"))
	float MaxSearchAngle = 60.0f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On", meta=(ClampMin="0.0", Units="deg"))
	float DistanceScoreWeight = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On", meta=(ClampMin="0.0", Units="s"))
	float LostSightGraceTime = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On|Switching", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SwitchInputThreshold = 0.7f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On|Switching", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SwitchInputResetThreshold = 0.65f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On|Camera", meta=(ClampMin="0.0"))
	float CameraInterpSpeed = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Combat|Lock On|Camera", meta=(Units="deg"))
	float CameraPitchOffset = -15.0f;

	UPROPERTY(Transient)
	TObjectPtr<ULockOnTargetComponent> LockedTarget = nullptr;

	float LostSightTime = 0.0f;
	bool bIsSwitchInputArmed = true;

	UPROPERTY(BlueprintAssignable, Category="Combat|Lock On", meta=(AllowPrivateAccess="true"))
	FOnLockOnTargetChanged OnTargetChanged;
};

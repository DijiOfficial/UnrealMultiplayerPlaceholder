#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/FighterGameplayAbility.h"
#include "MeleeAttackAbility.generated.h"

class UAbilityTask_MeleeHitSweep;
class ULockOnTargetComponent;
class UMeleeAttackData;

UCLASS(Abstract)
class UMeleeAttackAbility : public UFighterGameplayAbility
{
	GENERATED_BODY()

public:
	UMeleeAttackAbility();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle handle, const FGameplayAbilityActorInfo* actorInfo, const FGameplayAbilityActivationInfo activationInfo, const FGameplayEventData* triggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle handle, const FGameplayAbilityActorInfo* actorInfo, const FGameplayAbilityActivationInfo activationInfo, const bool replicateEndAbility, const bool wasCancelled) override;

private:
	UFUNCTION()
	void HandleMontageEnded();

	UFUNCTION()
	void StartTracking();

	UFUNCTION()
	void StopTracking();

	UFUNCTION()
	void StartHitWindow();

	UFUNCTION()
	void StopHitWindow();

	UFUNCTION()
	void OpenComboCancelWindow();

	UFUNCTION()
	void CloseComboCancelWindow();

	void SetWarpTargets() const;
	void ClearWarpTargets() const;
	void ReadMontageWindows();
	void ScheduleWindows();
	void ScheduleCall(const float delay, const FName functionName);
	void PlayAttackMontage();
	void ListenForClientHits();
	void StopListeningForClientHits();

	void HandleHitDetected(const FHitResult& hitResult);
	void SendHitToServer(const FHitResult& hitResult) const;
	void HandleClientHitData(const FGameplayAbilityTargetDataHandle& dataHandle, FGameplayTag applicationTag);
	void ConfirmHit(const FHitResult& hitResult);
	bool CanDamage(const AActor* actor) const;
	bool IsAttackInMoveset() const;

	UPROPERTY(Transient)
	TObjectPtr<const UMeleeAttackData> Attack = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ULockOnTargetComponent> AttackTarget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAbilityTask_MeleeHitSweep> HitSweepTask = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> ConfirmedHitActors;

	float TrackingStartTime = -1.0f;
	float TrackingDuration = 0.0f;
	float HitWindowStartTime = -1.0f;
	float HitWindowDuration = 0.0f;
	float ComboCancelWindowStartTime = -1.0f;
	float ComboCancelWindowDuration = 0.0f;
	bool bHasNotifiedAttackStarted = false;
	FName HitSocketName = NAME_None;
	float HitRadius = 0.0f;
	FDelegateHandle ClientHitDataHandle;
};

#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/FighterGameplayAbility.h"
#include "MeleeAttackAbility.generated.h"

class UAbilityTask_MeleeHitSweep;
class UAnimMontage;
class ULockOnTargetComponent;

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
	void StartLunge();

	UFUNCTION()
	void StartTracking();

	UFUNCTION()
	void StopTracking();

	UFUNCTION()
	void StartHitWindow();

	UFUNCTION()
	void StopHitWindow();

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

	UPROPERTY(EditDefaultsOnly, Category="Melee")
	TObjectPtr<UAnimMontage> AttackMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Melee", meta=(ClampMin="0.0"))
	float Damage = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee|Lunge", meta=(ClampMin="0.0", Units="cm"))
	float LungeMaxDistance = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee|Lunge", meta=(ClampMin="0.0", Units="cm"))
	float LungeStopDistance = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee|Lunge", meta=(ClampMin="0.0", Units="cm"))
	float UnlockedLungeDistance = 150.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee|Tracking", meta=(ClampMin="0.0", Units="deg"))
	float TrackingTurnRate = 360.0f;

	UPROPERTY(EditDefaultsOnly, Category="Melee|Server Check", meta=(ClampMin="0.0", Units="cm"))
	float MaxHitDistance = 350.0f;

	UPROPERTY(Transient)
	TObjectPtr<ULockOnTargetComponent> AttackTarget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAbilityTask_MeleeHitSweep> HitSweepTask = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> ConfirmedHitActors;

	float LungeStartTime = -1.0f;
	float LungeDuration = 0.0f;
	float TrackingStartTime = -1.0f;
	float TrackingDuration = 0.0f;
	float HitWindowStartTime = -1.0f;
	float HitWindowDuration = 0.0f;
	FName HitSocketName = NAME_None;
	float HitRadius = 0.0f;
	FDelegateHandle ClientHitDataHandle;
};

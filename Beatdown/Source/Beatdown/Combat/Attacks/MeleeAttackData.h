#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MeleeAttackData.generated.h"

class UAnimMontage;

UCLASS(BlueprintType)
class UMeleeAttackData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UAnimMontage* GetMontage() const { return Montage; }
	float GetDamage() const { return Damage; }
	float GetStunDamage() const { return StunDamage; }
	float GetStaminaCost() const { return StaminaCost; }
	float GetTrackingTurnRate() const { return TrackingTurnRate; }
	float GetMaxHitDistance() const { return MaxHitDistance; }
	float GetWarpMaxDistance() const { return WarpMaxDistance; }
	float GetWarpStopDistance() const { return WarpStopDistance; }
	const UMeleeAttackData* GetNextAttack() const { return NextAttack; }
	float GetComboContinueTime() const { return ComboContinueTime; }

private:
	UPROPERTY(EditDefaultsOnly, Category="Attack")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Attack", meta=(ClampMin="0.0"))
	float Damage = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category="Attack", meta=(ClampMin="0.0"))
	float StunDamage = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Attack", meta=(ClampMin="0.0"))
	float StaminaCost = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Attack|Tracking", meta=(ClampMin="0.0", Units="deg"))
	float TrackingTurnRate = 360.0f;

	UPROPERTY(EditDefaultsOnly, Category="Attack|Motion Warping", meta=(ClampMin="0.0", Units="cm"))
	float WarpMaxDistance = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category="Attack|Motion Warping", meta=(ClampMin="0.0", Units="cm"))
	float WarpStopDistance = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category="Attack|Server Check", meta=(ClampMin="0.0", Units="cm"))
	float MaxHitDistance = 350.0f;

	UPROPERTY(EditDefaultsOnly, Category="Attack|Combo")
	TObjectPtr<UMeleeAttackData> NextAttack = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Attack|Combo", meta=(ClampMin="0.0", Units="s"))
	float ComboContinueTime = 0.5f;
};

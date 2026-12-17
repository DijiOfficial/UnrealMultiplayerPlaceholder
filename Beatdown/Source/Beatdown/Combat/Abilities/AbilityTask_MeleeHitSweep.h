#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "AbilityTask_MeleeHitSweep.generated.h"

class USkeletalMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMeleeHitDetected, const FHitResult&);

UCLASS()
class UAbilityTask_MeleeHitSweep : public UAbilityTask
{
	GENERATED_BODY()

public:
	UAbilityTask_MeleeHitSweep();

	static UAbilityTask_MeleeHitSweep* CreateMeleeHitSweep(UGameplayAbility* owningAbility, USkeletalMeshComponent* mesh, const FName socketName, const float radius);

	virtual void Activate() override;
	virtual void TickTask(const float deltaTime) override;

	FOnMeleeHitDetected& GetOnHitDetected() { return OnHitDetected; }

private:
	void Sweep(const FVector& startLocation, const FVector& endLocation);

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Mesh = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> HitActors;

	FName SocketName = NAME_None;
	float Radius = 0.0f;
	FVector PreviousSocketLocation = FVector::ZeroVector;
	FOnMeleeHitDetected OnHitDetected;
};

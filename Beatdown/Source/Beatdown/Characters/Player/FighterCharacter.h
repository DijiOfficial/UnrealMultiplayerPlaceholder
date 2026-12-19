#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Character.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayTagContainer.h"
#include "Characters/Player/FighterResource.h"
#include "FighterCharacter.generated.h"

class UAbilitySystemComponent;
class UCameraComponent;
class UFighterCombatComponent;
class UFighterGameplayAbility;
class UFighterMovementComponent;
class UFighterSpringArmComponent;
class ULockOnComponent;
class ULockOnMarkerComponent;
class ULockOnTargetComponent;
class UMotionWarpingComponent;
class UResourceComponent;

UCLASS(Abstract)
class AFighterCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	explicit AFighterCharacter(const FObjectInitializer& objectInitializer);

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintCallable, Category="Fighter|Movement")
	void MoveRelativeToCamera(const FVector2D& moveInput);

	UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Fighter|Movement")
	void StartRunning() const;

	UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Fighter|Movement")
	void StopRunning() const;

	UFUNCTION(BlueprintPure, Category="Fighter|Movement")
	UFighterMovementComponent* GetFighterMovement() const;

	UFUNCTION(BlueprintCallable, Category="Fighter|Camera")
	void RotateCamera(const FVector2D& lookInput);

	UFUNCTION(BlueprintPure, Category="Fighter|Resources")
	UResourceComponent* GetResource(const EFighterResource resource) const;

	UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Fighter|Abilities")
	bool ActivateAbilityByTag(const FGameplayTag abilityTag) const;

	void PlayMeleeHitFeedback(AActor* hitActor, const FVector& hitLocation);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastMeleeHitFeedback(AActor* hitActor, const FVector_NetQuantize& hitLocation);

	ULockOnComponent* GetLockOnComponent() const { return LockOnComponent; }
	UFighterCombatComponent* GetCombatComponent() const { return CombatComponent; }
	UMotionWarpingComponent* GetMotionWarpingComponent() const { return MotionWarpingComponent; }
	UFighterSpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }

protected:
	virtual void PostInitializeComponents() override;
	virtual void PossessedBy(AController* newController) override;
	virtual void UnPossessed() override;
	virtual void OnRep_PlayerState() override;

	UFUNCTION(BlueprintImplementableEvent, Category="Fighter|Combat")
	void OnMeleeHitLanded(AActor* hitActor, const FVector& hitLocation);

private:
	void InitializeAbilitySystem();
	void GrantDefaultAbilities();
	void ClearGrantedAbilities();

	UFUNCTION()
	void HandleLockOnTargetChanged(ULockOnTargetComponent* newTarget);

	UPROPERTY(EditDefaultsOnly, Category="Fighter|Abilities")
	TArray<TSubclassOf<UFighterGameplayAbility>> DefaultAbilities;

	TArray<FGameplayAbilitySpecHandle> GrantedAbilityHandles;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UFighterSpringArmComponent> CameraBoom = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCameraComponent> FollowCamera = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UResourceComponent> HealthComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<ULockOnComponent> LockOnComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<ULockOnTargetComponent> LockOnTargetComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<ULockOnMarkerComponent> LockOnMarkerComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UFighterCombatComponent> CombatComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent = nullptr;
};

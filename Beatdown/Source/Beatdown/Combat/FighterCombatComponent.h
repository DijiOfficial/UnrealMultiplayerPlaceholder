#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "FighterCombatComponent.generated.h"

class UMeleeAttackData;
class UMovesetData;

UCLASS(ClassGroup=(Fighter), meta=(BlueprintSpawnableComponent))
class UFighterCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFighterCombatComponent();

	UFUNCTION(BlueprintCallable, Category="Fighter|Combat")
	void PressLightAttack();

	UFUNCTION(BlueprintCallable, Category="Fighter|Combat")
	void PressHeavyAttack();

	void NotifyAttackStarted(const UMeleeAttackData* attack);
	void NotifyAttackEnded(const bool wasCancelled);
	void NotifyComboCancelWindowOpened();
	void NotifyComboCancelWindowClosed();

	const UMovesetData* GetMoveset() const { return Moveset; }

private:
	void HandleAttackInput(const FGameplayTag inputTag);
	bool CanStartAttackNow(const FGameplayTag inputTag) const;
	const UMeleeAttackData* SelectAttack(const FGameplayTag inputTag) const;
	const UMeleeAttackData* SelectLightAttack() const;
	bool StartAttack(const UMeleeAttackData* attack, const bool isComboAttack);
	void BufferInput(const FGameplayTag inputTag);
	void ClearBufferedInput();
	void ScheduleBufferedInputConsume();
	void ConsumeBufferedInput();
	bool IsLocallyControlled() const;
	float GetCurrentTime() const;

	UPROPERTY(EditDefaultsOnly, Category="Fighter|Combat")
	TObjectPtr<UMovesetData> Moveset = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<const UMeleeAttackData> CurrentAttack = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<const UMeleeAttackData> ComboAttack = nullptr;

	FGameplayTag BufferedInputTag;
	float BufferedInputTime = -1.0f;
	float LastAttackEndTime = -1.0f;
	bool bIsAttacking = false;
	bool bIsComboCancelWindowOpen = false;
	bool bIsStartingAttack = false;
};

#include "FighterCombatComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "Combat/Attacks/MeleeAttackData.h"
#include "Combat/Attacks/MovesetData.h"
#include "Combat/CombatSettings.h"
#include "Core/GameTags.h"

UFighterCombatComponent::UFighterCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UFighterCombatComponent::PressLightAttack()
{
	HandleAttackInput(GameTags::Input_Attack_Light);
}

void UFighterCombatComponent::PressHeavyAttack()
{
	HandleAttackInput(GameTags::Input_Attack_Heavy);
}

void UFighterCombatComponent::NotifyAttackStarted(const UMeleeAttackData* attack)
{
	CurrentAttack = attack;
	bIsAttacking = true;
	bIsComboCancelWindowOpen = false;
}

void UFighterCombatComponent::NotifyAttackEnded(const bool wasCancelled)
{
	CurrentAttack = nullptr;
	bIsAttacking = false;
	bIsComboCancelWindowOpen = false;

	if (bIsStartingAttack)
		return;

	LastAttackEndTime = GetCurrentTime();

	if (wasCancelled)
	{
		ComboAttack = nullptr;
	}

	ScheduleBufferedInputConsume();
}

void UFighterCombatComponent::NotifyComboCancelWindowOpened()
{
	bIsComboCancelWindowOpen = true;
	ScheduleBufferedInputConsume();
}

void UFighterCombatComponent::NotifyComboCancelWindowClosed()
{
	bIsComboCancelWindowOpen = false;
}

void UFighterCombatComponent::HandleAttackInput(const FGameplayTag inputTag)
{
	if (IsLocallyControlled() == false || Moveset == nullptr)
		return;

	if (CanStartAttackNow(inputTag) == false)
	{
		BufferInput(inputTag);
		return;
	}

	StartAttack(SelectAttack(inputTag), inputTag == GameTags::Input_Attack_Light);
}

bool UFighterCombatComponent::CanStartAttackNow(const FGameplayTag inputTag) const
{
	if (bIsAttacking == false)
		return true;

	if (inputTag != GameTags::Input_Attack_Light || bIsComboCancelWindowOpen == false)
		return false;

	return ComboAttack != nullptr && CurrentAttack == ComboAttack && ComboAttack->GetNextAttack() != nullptr;
}

const UMeleeAttackData* UFighterCombatComponent::SelectAttack(const FGameplayTag inputTag) const
{
	if (inputTag == GameTags::Input_Attack_Light)
		return SelectLightAttack();

	if (inputTag == GameTags::Input_Attack_Heavy)
		return Moveset->GetHeavyAttack();

	return nullptr;
}

const UMeleeAttackData* UFighterCombatComponent::SelectLightAttack() const
{
	if (ComboAttack != nullptr && ComboAttack->GetNextAttack() != nullptr)
	{
		const bool isComboAttackPlaying = bIsAttacking && CurrentAttack == ComboAttack;
		const bool isWithinContinueTime = bIsAttacking == false && GetCurrentTime() - LastAttackEndTime <= ComboAttack->GetComboContinueTime();
		if (isComboAttackPlaying || isWithinContinueTime)
			return ComboAttack->GetNextAttack();
	}

	return Moveset->GetLightComboStart();
}

bool UFighterCombatComponent::StartAttack(const UMeleeAttackData* attack, const bool isComboAttack)
{
	UAbilitySystemComponent* abilitySystemComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (attack == nullptr || abilitySystemComponent == nullptr)
		return false;

	FGameplayEventData eventData;
	eventData.EventTag = GameTags::Event_Attack;
	eventData.Instigator = GetOwner();
	eventData.Target = GetOwner();
	eventData.OptionalObject = attack;

	bIsStartingAttack = true;
	abilitySystemComponent->HandleGameplayEvent(GameTags::Event_Attack, &eventData);
	bIsStartingAttack = false;

	if (bIsAttacking == false || CurrentAttack != attack)
		return false;

	ComboAttack = isComboAttack ? attack : nullptr;
	ClearBufferedInput();
	return true;
}

void UFighterCombatComponent::BufferInput(const FGameplayTag inputTag)
{
	BufferedInputTag = inputTag;
	BufferedInputTime = GetCurrentTime();
}

void UFighterCombatComponent::ClearBufferedInput()
{
	BufferedInputTag = FGameplayTag();
	BufferedInputTime = -1.0f;
}

void UFighterCombatComponent::ScheduleBufferedInputConsume()
{
	if (BufferedInputTag.IsValid() == false)
		return;

	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UFighterCombatComponent::ConsumeBufferedInput);
}

void UFighterCombatComponent::ConsumeBufferedInput()
{
	if (BufferedInputTag.IsValid() == false)
		return;

	if (GetCurrentTime() - BufferedInputTime > GetDefault<UCombatSettings>()->GetInputBufferDuration())
	{
		ClearBufferedInput();
		return;
	}

	if (CanStartAttackNow(BufferedInputTag) == false)
		return;

	const FGameplayTag inputTag = BufferedInputTag;
	ClearBufferedInput();
	StartAttack(SelectAttack(inputTag), inputTag == GameTags::Input_Attack_Light);
}

bool UFighterCombatComponent::IsLocallyControlled() const
{
	const APawn* pawn = Cast<APawn>(GetOwner());
	return pawn != nullptr && pawn->IsLocallyControlled();
}

float UFighterCombatComponent::GetCurrentTime() const
{
	return GetWorld()->GetTimeSeconds();
}

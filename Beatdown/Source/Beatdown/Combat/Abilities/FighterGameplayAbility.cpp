#include "FighterGameplayAbility.h"

#include "Characters/Player/FighterCharacter.h"
#include "Characters/Player/FighterMovementComponent.h"

UFighterGameplayAbility::UFighterGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

AFighterCharacter* UFighterGameplayAbility::GetFighterCharacter() const
{
	return Cast<AFighterCharacter>(GetAvatarActorFromActorInfo());
}

UFighterMovementComponent* UFighterGameplayAbility::GetFighterMovement() const
{
	const AFighterCharacter* fighterCharacter = GetFighterCharacter();
	if (fighterCharacter == nullptr)
		return nullptr;

	return fighterCharacter->GetFighterMovement();
}

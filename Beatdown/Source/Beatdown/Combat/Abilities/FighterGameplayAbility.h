#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "FighterGameplayAbility.generated.h"

class AFighterCharacter;
class UFighterCombatComponent;
class UFighterMovementComponent;

UCLASS(Abstract)
class UFighterGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UFighterGameplayAbility();

protected:
	AFighterCharacter* GetFighterCharacter() const;
	UFighterMovementComponent* GetFighterMovement() const;
	UFighterCombatComponent* GetFighterCombat() const;
};

#include "MovesetData.h"

#include "Combat/Attacks/MeleeAttackData.h"

bool UMovesetData::ContainsAttack(const UMeleeAttackData* attack) const
{
	if (attack == nullptr)
		return false;

	if (attack == HeavyAttack)
		return true;

	TSet<const UMeleeAttackData*> visitedAttacks;
	const UMeleeAttackData* comboAttack = LightComboStart;
	while (comboAttack != nullptr && visitedAttacks.Contains(comboAttack) == false)
	{
		if (comboAttack == attack)
			return true;

		visitedAttacks.Add(comboAttack);
		comboAttack = comboAttack->GetNextAttack();
	}

	return false;
}

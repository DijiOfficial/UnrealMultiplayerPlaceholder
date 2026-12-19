#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MovesetData.generated.h"

class UMeleeAttackData;

UCLASS(BlueprintType)
class UMovesetData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	const UMeleeAttackData* GetLightComboStart() const { return LightComboStart; }
	const UMeleeAttackData* GetHeavyAttack() const { return HeavyAttack; }

	bool ContainsAttack(const UMeleeAttackData* attack) const;

private:
	UPROPERTY(EditDefaultsOnly, Category="Moveset")
	TObjectPtr<UMeleeAttackData> LightComboStart = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Moveset")
	TObjectPtr<UMeleeAttackData> HeavyAttack = nullptr;
};

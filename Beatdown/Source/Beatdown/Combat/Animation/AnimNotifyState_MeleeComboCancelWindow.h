#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_MeleeComboCancelWindow.generated.h"

UCLASS(meta=(DisplayName="Melee Combo Cancel Window"))
class UAnimNotifyState_MeleeComboCancelWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
};

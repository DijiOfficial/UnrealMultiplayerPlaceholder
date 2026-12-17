#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_MeleeLungeWindow.generated.h"

UCLASS(meta=(DisplayName="Melee Lunge Window"))
class UAnimNotifyState_MeleeLungeWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
};

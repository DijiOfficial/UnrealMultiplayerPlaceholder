#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_MeleeTrackingWindow.generated.h"

UCLASS(meta=(DisplayName="Melee Tracking Window"))
class UAnimNotifyState_MeleeTrackingWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
};

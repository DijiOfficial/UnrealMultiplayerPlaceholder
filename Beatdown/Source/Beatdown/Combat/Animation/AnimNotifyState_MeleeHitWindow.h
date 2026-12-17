#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_MeleeHitWindow.generated.h"

UCLASS(meta=(DisplayName="Melee Hit Window"))
class UAnimNotifyState_MeleeHitWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;

	FName GetSocketName() const { return SocketName; }
	float GetRadius() const { return Radius; }

private:
	UPROPERTY(EditAnywhere, Category="Melee")
	FName SocketName = TEXT("hand_r");

	UPROPERTY(EditAnywhere, Category="Melee", meta=(ClampMin="0.0", Units="cm"))
	float Radius = 25.0f;
};

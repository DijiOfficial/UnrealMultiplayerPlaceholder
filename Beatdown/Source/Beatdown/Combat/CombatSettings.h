#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CombatSettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Combat"))
class UCombatSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UCombatSettings();

	float GetInputBufferDuration() const { return InputBufferDuration; }

private:
	UPROPERTY(Config, EditAnywhere, Category="Input", meta=(ClampMin="0.0", Units="s"))
	float InputBufferDuration = 0.3f;
};

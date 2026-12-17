#pragma once

#include "CoreMinimal.h"
#include "RoundState.generated.h"

UENUM(BlueprintType)
enum class ERoundState : uint8
{
	Warmup,
	Playing,
	RoundOver,
	MatchOver
};

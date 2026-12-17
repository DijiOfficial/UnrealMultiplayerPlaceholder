#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "MatchGameMode.generated.h"

UCLASS()
class AMatchGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	AMatchGameMode();

	UFUNCTION(BlueprintCallable, Category="Match|Round")
	void StartNextRound() const;

protected:
	virtual void HandleMatchHasStarted() override;

	UFUNCTION(BlueprintImplementableEvent, Category="Match")
	void OnMatchStarted();

private:
	UPROPERTY(EditDefaultsOnly, Category="Match|Rules", meta=(ClampMin="1"))
	int32 ScoreTarget = 10;
};

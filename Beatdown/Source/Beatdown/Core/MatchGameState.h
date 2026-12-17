#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "Core/RoundState.h"
#include "MatchGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundStateChanged, ERoundState, newRoundState);

UCLASS()
class AMatchGameState : public AGameState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Match|Round")
	ERoundState GetRoundState() const { return RoundState; }

	UFUNCTION(BlueprintPure, Category="Match|Round")
	int32 GetRoundNumber() const { return RoundNumber; }

	UFUNCTION(BlueprintPure, Category="Match|Rules")
	int32 GetScoreTarget() const { return ScoreTarget; }

	void SetRoundState(ERoundState newRoundState);
	void SetRoundNumber(const int32 newRoundNumber) { RoundNumber = newRoundNumber; }
	void SetScoreTarget(const int32 newScoreTarget) { ScoreTarget = newScoreTarget; }

private:
	UFUNCTION()
	void OnRep_RoundState() const;

	UPROPERTY(ReplicatedUsing=OnRep_RoundState)
	ERoundState RoundState = ERoundState::Warmup;

	UPROPERTY(Replicated)
	int32 RoundNumber = 0;

	UPROPERTY(Replicated)
	int32 ScoreTarget = 0;

	UPROPERTY(BlueprintAssignable, Category="Match|Round", meta=(AllowPrivateAccess="true"))
	FOnRoundStateChanged OnRoundStateChanged;
};

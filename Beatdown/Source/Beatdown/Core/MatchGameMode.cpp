#include "MatchGameMode.h"

#include "Core/FighterPlayerController.h"
#include "Core/FighterPlayerState.h"
#include "Core/MatchGameState.h"

AMatchGameMode::AMatchGameMode()
{
	GameStateClass = AMatchGameState::StaticClass();
	PlayerStateClass = AFighterPlayerState::StaticClass();
	PlayerControllerClass = AFighterPlayerController::StaticClass();
}

void AMatchGameMode::StartNextRound() const
{
	AMatchGameState* matchGameState = GetGameState<AMatchGameState>();
	if (matchGameState == nullptr)
		return;

	matchGameState->SetRoundNumber(matchGameState->GetRoundNumber() + 1);
	matchGameState->SetScoreTarget(ScoreTarget);
	matchGameState->SetRoundState(ERoundState::Playing);
}

void AMatchGameMode::HandleMatchHasStarted()
{
	Super::HandleMatchHasStarted();

	OnMatchStarted();
}

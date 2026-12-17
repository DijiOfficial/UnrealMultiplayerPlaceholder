#include "MatchGameState.h"

#include "Net/UnrealNetwork.h"

void AMatchGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMatchGameState, RoundState);
	DOREPLIFETIME(AMatchGameState, RoundNumber);
	DOREPLIFETIME(AMatchGameState, ScoreTarget);
}

void AMatchGameState::SetRoundState(const ERoundState newRoundState)
{
	RoundState = newRoundState;
	OnRoundStateChanged.Broadcast(RoundState);
}

void AMatchGameState::OnRep_RoundState() const
{
	OnRoundStateChanged.Broadcast(RoundState);
}

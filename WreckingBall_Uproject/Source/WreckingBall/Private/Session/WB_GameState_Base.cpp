#include "Session/WB_GameState_Base.h"

#include "GameFramework/PlayerState.h"
#include "Match/WB_TeamLibrary.h"
#include "NativeGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "Session/WB_PlayerState.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBSessionState, Log, All);

/** Phase that draws the seed of the countdown (the tag itself lives in DefaultGameplayTags.ini). */
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_WB_MatchPhase_Countdown, "Match.Phase.Countdown");

void AWB_GameState_Base::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWB_GameState_Base, bJoinLocked);
	DOREPLIFETIME(AWB_GameState_Base, TeamColors);
	DOREPLIFETIME(AWB_GameState_Base, bAllPlayersLoaded);
	DOREPLIFETIME(AWB_GameState_Base, MatchPhase);
	DOREPLIFETIME(AWB_GameState_Base, MatchScores);
	DOREPLIFETIME(AWB_GameState_Base, MatchClock);
	DOREPLIFETIME(AWB_GameState_Base, CountdownStepsLeft);
	DOREPLIFETIME(AWB_GameState_Base, CountdownSeed);
	DOREPLIFETIME(AWB_GameState_Base, bKickedOff);
	DOREPLIFETIME(AWB_GameState_Base, FieldPlayers);
	DOREPLIFETIME(AWB_GameState_Base, BallCarrier);
}

void AWB_GameState_Base::SetAllPlayersLoaded(bool bLoaded)
{
	if (bLoaded == bAllPlayersLoaded)
	{
		return;
	}
	bAllPlayersLoaded = bLoaded;
	OnRep_AllPlayersLoaded();
}

void AWB_GameState_Base::OnRep_AllPlayersLoaded()
{
	UE_LOG(LogWBSessionState, Log, TEXT("All players loaded: %s."), bAllPlayersLoaded ? TEXT("yes") : TEXT("waiting"));
	if (bAllPlayersLoaded)
	{
		OnAllPlayersLoaded.Broadcast();
	}
}

void AWB_GameState_Base::SetJoinLocked(bool bLocked)
{
	if (bLocked == bJoinLocked)
	{
		return;
	}
	bJoinLocked = bLocked;
	OnRep_JoinLocked();
}

void AWB_GameState_Base::OnRep_JoinLocked()
{
	OnJoinLockChanged.Broadcast(bJoinLocked);
}

void AWB_GameState_Base::SetTeamColors(const TArray<int32>& NewColors)
{
	if (NewColors == TeamColors)
	{
		return;
	}
	if (!NewColors.IsEmpty())
	{
		const UWB_TeamDefinitionData* Definitions = UWB_TeamLibrary::GetTeamDefinitions();
		if (!Definitions)
		{
			return;
		}
		if (NewColors.Num() != 2 || NewColors[0] == NewColors[1] || !Definitions->ChoosableTeams.IsValidIndex(NewColors[0]) || !Definitions->ChoosableTeams.IsValidIndex(NewColors[1]))
		{
			UE_LOG(LogWBSessionState, Warning, TEXT("SetTeamColors refused: two different indices of Choosable Teams expected in %s."), *Definitions->GetName());
			return;
		}
	}
	TeamColors = NewColors;
	OnRep_TeamColors();
}

void AWB_GameState_Base::OnRep_TeamColors()
{
	OnTeamColorsChanged.Broadcast();
}

int32 AWB_GameState_Base::GetHumanCount() const
{
	int32 Count = 0;
	for (const APlayerState* PlayerState : PlayerArray)
	{
		Count += PlayerState && !PlayerState->IsABot() && !PlayerState->IsInactive() ? 1 : 0;
	}
	return Count;
}

float AWB_GameState_Base::GetMatchTimeRemaining() const
{
	const double Seconds = MatchClock.bRunning ? MatchClock.EndServerTime - GetServerWorldTimeSeconds() : MatchClock.SecondsLeft;
	return static_cast<float>(FMath::Max(Seconds, 0.0));
}

void AWB_GameState_Base::SetMatchPhase(FGameplayTag NewPhase)
{
	if (!HasAuthority() || NewPhase == MatchPhase)
	{
		return;
	}
	MatchPhase = NewPhase;
	if (MatchPhase == TAG_WB_MatchPhase_Countdown)
	{
		CountdownSeed = FMath::Rand();
	}
	OnRep_MatchPhase();
	ForceNetUpdate();
}

void AWB_GameState_Base::OnRep_MatchPhase()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

void AWB_GameState_Base::SetMatchClock(float SecondsLeft, bool bRunning)
{
	if (!HasAuthority())
	{
		return;
	}
	MatchClock.bRunning = bRunning;
	MatchClock.SecondsLeft = FMath::Max(SecondsLeft, 0.f);
	MatchClock.EndServerTime = GetServerWorldTimeSeconds() + MatchClock.SecondsLeft;
	ForceNetUpdate();
}

void AWB_GameState_Base::NotifyCountdownStep(int32 StepsLeft)
{
	if (HasAuthority())
	{
		MulticastCountdownStep(StepsLeft, CountdownSeed);
	}
}

void AWB_GameState_Base::MulticastCountdownStep_Implementation(int32 StepsLeft, int32 Seed)
{
	CountdownStepsLeft = StepsLeft;
	CountdownSeed = Seed;
	OnCountdownStep.Broadcast(StepsLeft, Seed);
}

void AWB_GameState_Base::NotifyKickoff(bool bMatchStart)
{
	if (HasAuthority())
	{
		MulticastKickoff(bMatchStart);
	}
}

void AWB_GameState_Base::MulticastKickoff_Implementation(bool bMatchStart)
{
	bKickedOff = true;
	OnKickoff.Broadcast(bMatchStart);
}

void AWB_GameState_Base::NotifyGoal(int32 ScoringTeam, int32 Team0Score, int32 Team1Score, FVector BallLocation)
{
	if (HasAuthority())
	{
		MulticastGoal(ScoringTeam, Team0Score, Team1Score, BallLocation, FMath::Rand());
	}
}

void AWB_GameState_Base::MulticastGoal_Implementation(int32 ScoringTeam, int32 Team0Score, int32 Team1Score, FVector_NetQuantize BallLocation, int32 Seed)
{
	// The event can arrive before the replicated scores: it carries them, so a listener always reads the new score.
	ApplyMatchScores(Team0Score, Team1Score);
	OnGoalScored.Broadcast(ScoringTeam, BallLocation, Seed);
}

void AWB_GameState_Base::NotifyBallOut(FVector BallLocation)
{
	if (HasAuthority())
	{
		MulticastBallOut(BallLocation, FMath::Rand());
	}
}

void AWB_GameState_Base::MulticastBallOut_Implementation(FVector_NetQuantize BallLocation, int32 Seed)
{
	OnBallOut.Broadcast(BallLocation, Seed);
}

void AWB_GameState_Base::ApplyMatchScores(int32 Team0Score, int32 Team1Score)
{
	const TArray<int32> NewScores = { Team0Score, Team1Score };
	if (NewScores != MatchScores)
	{
		MatchScores = NewScores;
		OnRep_MatchScores();
	}
}

void AWB_GameState_Base::OnRep_MatchScores()
{
	OnMatchScoreChanged.Broadcast(GetMatchScore(0), GetMatchScore(1));
}

TArray<AWB_PlayerState*> AWB_GameState_Base::GetFieldPlayers(int32 TeamIndex) const
{
	TArray<AWB_PlayerState*> Players;
	for (const FWB_MatchFieldPlayer& Item : FieldPlayers)
	{
		if (Item.TeamIndex == TeamIndex && IsValid(Item.Player))
		{
			Players.Add(Item.Player);
		}
	}
	return Players;
}

void AWB_GameState_Base::SetFieldPlayers(const TArray<FWB_MatchFieldPlayer>& NewPlayers)
{
	if (HasAuthority() && NewPlayers != FieldPlayers)
	{
		FieldPlayers = NewPlayers;
		OnRep_FieldPlayers();
	}
}

void AWB_GameState_Base::OnRep_FieldPlayers()
{
	OnFieldPlayersChanged.Broadcast();
}

void AWB_GameState_Base::SetBallCarrier(AWB_PlayerState* NewCarrier)
{
	if (HasAuthority() && NewCarrier != BallCarrier)
	{
		BallCarrier = NewCarrier;
		OnRep_BallCarrier();
		ForceNetUpdate();
	}
}

void AWB_GameState_Base::OnRep_BallCarrier()
{
	OnBallCarrierChanged.Broadcast(BallCarrier);
}

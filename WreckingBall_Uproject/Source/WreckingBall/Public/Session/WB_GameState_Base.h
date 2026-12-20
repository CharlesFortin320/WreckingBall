#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/GameStateBase.h"
#include "GameplayTagContainer.h"
#include "WB_GameState_Base.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnJoinLockChanged, bool, bLocked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnTeamColorsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnAllPlayersLoaded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnMatchPhaseChanged, FGameplayTag, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnMatchScoreChanged, int32, Team0Score, int32, Team1Score);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnCountdownStep, int32, StepsLeft, int32, Seed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnKickoff, bool, bMatchStart);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWB_OnGoalScored, int32, ScoringTeam, FVector, BallLocation, int32, Seed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnMatchBallOut, FVector, BallLocation, int32, Seed);

/**
 * Match clock as every machine computes it: the server sends it only when the clock starts, stops or jumps, never every second.
 * Running: the time left is EndServerTime minus the server clock. Stopped: it is SecondsLeft.
 */
USTRUCT()
struct FWB_MatchClock
{
	GENERATED_BODY()

	/** True while the time runs down. */
	UPROPERTY()
	bool bRunning = false;

	/** Time left when the clock was last started or stopped. */
	UPROPERTY()
	float SecondsLeft = 0.f;

	/** Server world time at which a running clock reaches zero. */
	UPROPERTY()
	double EndServerTime = 0.0;
};

/**
 * Shared state of a play session, replicated to every machine (devis fondations-hub, R1): base of the hub and match GameStates.
 * Holds the common choices; written only by the server (through the GameMode), read by widgets and stations.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_GameState_Base : public AGameStateBase
{
	GENERATED_BODY()

public:
	/** True when no player may arrive any more (a match was proposed, HM-24, or the session travels). */
	UFUNCTION(BlueprintPure, Category = "Session")
	bool IsJoinLocked() const { return bJoinLocked; }

	/** Server only (the GameMode calls it). Locks or unlocks the arrivals and fires OnJoinLockChanged when it changes. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session")
	void SetJoinLocked(bool bLocked);

	/** Called after the arrival lock changed, on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Session")
	FWB_OnJoinLockChanged OnJoinLockChanged;

	/** Number of humans in the session (PlayerStates that are not bots), all machines together. */
	UFUNCTION(BlueprintPure, Category = "Session")
	int32 GetHumanCount() const;

	/**
	 * Colors of team 0 and team 1 in this match: indices in Choosable Teams of the team definitions. Empty without a match launch (hub, gyms,
	 * map opened directly): the teams are then red and blue. To show a team, read UWB_TeamLibrary::GetTeamDefinition instead.
	 */
	UFUNCTION(BlueprintPure, Category = "Session|Team")
	const TArray<int32>& GetTeamColors() const { return TeamColors; }

	/**
	 * Server only (the GameMode calls it when the match map starts). Sets the colors of team 0 and team 1 (indices in Choosable Teams) and fires
	 * OnTeamColorsChanged. Empty: back to red and blue. Refused, with a warning, when they are not two different valid indices.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Team")
	void SetTeamColors(const TArray<int32>& NewColors);

	/** Called after the team colors changed, on the server and the clients: read UWB_TeamLibrary::GetTeamDefinition again. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Team")
	FWB_OnTeamColorsChanged OnTeamColorsChanged;

	// ---- Loading ----

	/**
	 * True when every human of the session has loaded this map (Loading.State.Ready), or when the wait ran out (MaxWaitTime of
	 * DA_LoadingScreen_Default). True at once on a map not reached by a session travel (direct start, gym). The match must not start before.
	 */
	UFUNCTION(BlueprintPure, Category = "Session|Loading")
	bool AreAllPlayersLoaded() const { return bAllPlayersLoaded; }

	/** Server only (AWB_GameMode_Base). Sets the flag and fires OnAllPlayersLoaded when it becomes true. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Loading")
	void SetAllPlayersLoaded(bool bLoaded);

	/** Called once every human has loaded the map (or the wait ran out), on the server and the clients. Read AreAllPlayersLoaded first: it may already be true. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Loading")
	FWB_OnAllPlayersLoaded OnAllPlayersLoaded;

	// ---- Match (devis ui-match, lot 4) ----
	// The GameMode (BP_SoccerGamemode) stays the authority and publishes here. The match UI reads only this, on the host and on the guests.

	/** Phase of the match (Match.Phase.*). Empty before the match starts, and in the hub. */
	UFUNCTION(BlueprintPure, Category = "Session|Match")
	FGameplayTag GetMatchPhase() const { return MatchPhase; }

	/** Goals scored by a team (0 = red side, 1 = blue side). 0 for another index. */
	UFUNCTION(BlueprintPure, Category = "Session|Match", meta = (ReturnDisplayName = "Score"))
	int32 GetMatchScore(int32 TeamIndex) const { return MatchScores.IsValidIndex(TeamIndex) ? MatchScores[TeamIndex] : 0; }

	/** Seconds left in the match, computed from the server clock on every machine. Never below zero. */
	UFUNCTION(BlueprintPure, Category = "Session|Match", meta = (ReturnDisplayName = "Seconds"))
	float GetMatchTimeRemaining() const;

	/** True while the time runs down (false during the countdown, after a goal, after a ball out and at the end). */
	UFUNCTION(BlueprintPure, Category = "Session|Match")
	bool IsMatchClockRunning() const { return MatchClock.bRunning; }

	/** Number shown by the countdown (3, 2, 1, then 0 for GO!). Only means something while the phase is Match.Phase.Countdown. */
	UFUNCTION(BlueprintPure, Category = "Session|Match")
	int32 GetCountdownStepsLeft() const { return CountdownStepsLeft; }

	/** Seed of the countdown, the same for all its numbers and on every machine. A HUD created after the first number reads it here. */
	UFUNCTION(BlueprintPure, Category = "Session|Match")
	int32 GetCountdownSeed() const { return CountdownSeed; }

	/** True after the first GO! of the match. A HUD created later shows the scoreboard at once, without its entrance. */
	UFUNCTION(BlueprintPure, Category = "Session|Match")
	bool HasKickedOff() const { return bKickedOff; }

	/** Server only (the GameMode calls it). Sets the phase and fires OnMatchPhaseChanged when it changes. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match")
	void SetMatchPhase(FGameplayTag NewPhase);

	/** Server only. Publishes the clock; call it each time the timer of the match starts, stops or jumps (goal, ball out, restart, debug). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match")
	void SetMatchClock(float SecondsLeft, bool bRunning);

	/** Server only. Announces a number of the countdown (3, 2, 1, 0 = GO!) on every machine. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match")
	void NotifyCountdownStep(int32 StepsLeft);

	/** Server only. Announces that the play starts. bMatchStart: true for the GO! of the match, false for a restart after a goal or a ball out. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match")
	void NotifyKickoff(bool bMatchStart);

	/** Server only. Publishes the new scores and announces the goal on every machine. BallLocation: where the ball was when the goal counted. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match")
	void NotifyGoal(int32 ScoringTeam, int32 Team0Score, int32 Team1Score, FVector BallLocation);

	/** Server only. Announces on every machine that the ball left the play area. BallLocation: where it went out. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match")
	void NotifyBallOut(FVector BallLocation);

	/** Called after the phase changed, on the server and the clients. A widget created later reads GetMatchPhase first. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnMatchPhaseChanged OnMatchPhaseChanged;

	/** Called after the score changed, on the server and the clients. A widget created later reads GetMatchScore first. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnMatchScoreChanged OnMatchScoreChanged;

	/** Called once per number of the countdown (0 = GO!), on the server and the clients. Seed: the same for all the numbers (GetCountdownSeed). Never replayed for a late player. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnCountdownStep OnCountdownStep;

	/** Called once when the play starts (bMatchStart: GO! of the match; false: a restart), on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnKickoff OnKickoff;

	/** Called once per goal, on the server and the clients; GetMatchScore already has the new score. Never replayed for a late player. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnGoalScored OnGoalScored;

	/** Called once when the ball leaves the play area, on the server and the clients. Never replayed for a late player. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnMatchBallOut OnBallOut;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_JoinLocked();

	/** True when no player may arrive any more. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_JoinLocked, Category = "Session")
	bool bJoinLocked = false;

	UFUNCTION()
	void OnRep_TeamColors();

	/** Colors of team 0 and team 1 (indices in Choosable Teams of the team definitions). Empty: red and blue. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_TeamColors, Category = "Session|Team")
	TArray<int32> TeamColors;

	UFUNCTION()
	void OnRep_AllPlayersLoaded();

	/** True when every human has loaded this map, or the wait ran out. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_AllPlayersLoaded, Category = "Session|Loading")
	bool bAllPlayersLoaded = true;

	UFUNCTION()
	void OnRep_MatchPhase();

	/** Phase of the match (Match.Phase.*). */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_MatchPhase, Category = "Session|Match")
	FGameplayTag MatchPhase;

	UFUNCTION()
	void OnRep_MatchScores();

	/** Goals of team 0 and team 1. Empty before the first goal. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_MatchScores, Category = "Session|Match")
	TArray<int32> MatchScores;

	/** Clock of the match (see FWB_MatchClock). */
	UPROPERTY(Replicated)
	FWB_MatchClock MatchClock;

	/** Last number of the countdown. */
	UPROPERTY(VisibleInstanceOnly, Replicated, Category = "Session|Match")
	int32 CountdownStepsLeft = 0;

	/** Seed of the countdown, drawn when the phase becomes Match.Phase.Countdown. */
	UPROPERTY(Replicated)
	int32 CountdownSeed = 0;

	/** True after the first GO! of the match. */
	UPROPERTY(VisibleInstanceOnly, Replicated, Category = "Session|Match")
	bool bKickedOff = false;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastCountdownStep(int32 StepsLeft, int32 Seed);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastKickoff(bool bMatchStart);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastGoal(int32 ScoringTeam, int32 Team0Score, int32 Team1Score, FVector_NetQuantize BallLocation, int32 Seed);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastBallOut(FVector_NetQuantize BallLocation, int32 Seed);

	/** Stores the scores and fires OnMatchScoreChanged when they change. */
	void ApplyMatchScores(int32 Team0Score, int32 Team1Score);
};

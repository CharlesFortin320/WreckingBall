#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/GameStateBase.h"
#include "GameplayTagContainer.h"
#include "Engine/TimerHandle.h"
#include "UI/Motion/WB_MotionSet.h"
#include "WB_GameState_Base.generated.h"

class AWB_PlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnJoinLockChanged, bool, bLocked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnTeamColorsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnAllPlayersLoaded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnLoadingOver);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnMatchPhaseChanged, FGameplayTag, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnMatchScoreChanged, int32, Team0Score, int32, Team1Score);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnCountdownStep, int32, StepsLeft, int32, Seed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnKickoff, bool, bMatchStart);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWB_OnGoalScored, int32, ScoringTeam, FVector, BallLocation, int32, Seed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnMatchBallOut, FVector, BallLocation, int32, Seed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWB_OnGoalTransition, int32, ScoringTeam, FVector, BallLocation, int32, Seed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnFieldPlayersChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnBallCarrierChanged, AWB_PlayerState*, NewCarrier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnMotionStepFinished, FGameplayTag, Group);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnScreenFade, float, ToAlpha, float, Duration);

/** Version of a motion sequence drawn by the server for one group (UI.Motion.*): the one every screen plays, and the one Avoid Repeat skips next time. */
USTRUCT()
struct FWB_MotionPick
{
	GENERATED_BODY()

	/** Kind of sequence (UI.Motion.*). */
	UPROPERTY()
	FGameplayTag Group;

	/** Index of the drawn version in the group of the Motion Set. -1: nothing was drawn (no version). */
	UPROPERTY()
	int32 Index = INDEX_NONE;
};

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

/** One field player of the match, human or bot, as the match UI shows it. Its place in the list never changes when a human switches character. */
USTRUCT()
struct FWB_MatchFieldPlayer
{
	GENERATED_BODY()

	/** Team of the player (0 = red side, 1 = blue side). */
	UPROPERTY()
	int32 TeamIndex = -1;

	/** The player: name, look, human or bot. */
	UPROPERTY()
	TObjectPtr<AWB_PlayerState> Player;

	bool operator==(const FWB_MatchFieldPlayer& Other) const { return TeamIndex == Other.TeamIndex && Player == Other.Player; }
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

	/**
	 * True once the loading of this map is over for the match: every player is loaded and the loading screen of the server has faded out
	 * (devis chargement A5c: the countdown starts here). True at once on a map not reached by a session travel (direct start, gym).
	 */
	UFUNCTION(BlueprintPure, Category = "Session|Loading")
	bool IsLoadingOver() const { return bLoadingOver; }

	/** Server only (AWB_GameMode_Base). Sets the flag and fires OnLoadingOver when it becomes true. */
	void SetLoadingOver(bool bOver);

	/** Called once the loading of this map is over (IsLoadingOver), on the server and the clients. Read IsLoadingOver first: it may already be true. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Loading")
	FWB_OnLoadingOver OnLoadingOver;

	/** Number of the session travel that brought the session to this map (0: none, direct start). A loading report of another trip is ignored. */
	int32 GetSessionTravelId() const { return SessionTravelId; }

	/** Server only (AWB_GameMode_Base::InitGameState, from the travel URL). */
	void SetSessionTravelId(int32 TravelId);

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

	/**
	 * Server only. Plays the goal transition (UI.Motion.GoalTransition) of the last goal on every machine, in the color of the team that
	 * scored, and makes the match flow wait for it. Call it when the SCORE! step is over. Returns false when the Motion Set has no version
	 * to play: nothing starts, the caller goes on with the plain fade.
	 * @param BallLocation Where the ball is now, for the transitions that start from it.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match|Flow", meta = (ReturnDisplayName = "Playing"))
	bool NotifyGoalTransition(FVector BallLocation);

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

	/** Called once when the goal transition starts, on the server and the clients (ScoringTeam: its color). Never replayed for a late player. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match|Flow")
	FWB_OnGoalTransition OnGoalTransition;

	// ---- Match flow (devis flow-match, F1-F2) ----
	// The server draws the version of each sequence (countdown, OUT!, SCORE!); every screen plays that one. A step that plays a sequence waits
	// until the host's screen confirms its end (ConfirmMotionFinished), or until its fallback delay, then fires OnMotionStepFinished on the server.

	/**
	 * Version of Group drawn by the server for the current (or last) sequence of that group: the one to play. Returns false when nothing was
	 * drawn (no version in the Motion Set, no event yet) or the Motion Set is missing.
	 * @param Group Kind of sequence (UI.Motion.*).
	 * @param OutVariant The version to play.
	 * @param OutIndex Its index in the group, -1 when nothing was drawn.
	 */
	UFUNCTION(BlueprintPure, Category = "Session|Match|Flow", meta = (ReturnDisplayName = "Found"))
	bool GetMotionVariant(FGameplayTag Group, FWB_MotionVariant& OutVariant, int32& OutIndex) const;

	/**
	 * Says that the sequence of Group has ended on this screen. Only the host counts (ignored on a guest): call it from the overlay at the
	 * natural end of each sequence. The step waiting for Group then ends (after its HoldAfterSequence of DA_MatchFlow_Default).
	 */
	UFUNCTION(BlueprintCallable, Category = "Session|Match|Flow")
	void ConfirmMotionFinished(FGameplayTag Group);

	/** Server only. Group of the sequence the match flow waits for, empty when none. For debug and tests. */
	UFUNCTION(BlueprintPure, Category = "Session|Match|Flow")
	FGameplayTag GetPendingMotionStep() const { return PendingMotionGroup; }

	/**
	 * Server only. Called when a step that plays a sequence is over: confirmed by the host's screen, fallback delay reached, or no version to
	 * play (then at the next frame). Group: UI.Motion.Countdown (after each number but GO!), UI.Motion.Out, UI.Motion.Score.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match|Flow")
	FWB_OnMotionStepFinished OnMotionStepFinished;

	/**
	 * Server only. Fades the screens of every machine: to black (ToAlpha 1) or back (ToAlpha 0), with the length and color of
	 * DA_MatchFlow_Default, and fires OnScreenFade everywhere. Returns the length of the fade (0 without the Data Asset, with a warning).
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Match|Flow", meta = (ReturnDisplayName = "Duration"))
	float NotifyScreenFade(float ToAlpha);

	/** Called when the screens start a fade (ToAlpha 1: to black, 0: back), on the server and the clients. The Derby hides during the black screen. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match|Flow")
	FWB_OnScreenFade OnScreenFade;

	/**
	 * Server only. Game seconds to wait before the fade to black of the kickoff. 0 without a goal transition; during one, the fade ends when
	 * the transition covers the screen (cue Covered of the drawn version, Motion Set).
	 */
	UFUNCTION(BlueprintPure, Category = "Session|Match|Flow", meta = (ReturnDisplayName = "Seconds"))
	float GetKickoffFadeOutDelay() const;

	/**
	 * Server only. Game seconds of black screen between the two fades of the kickoff. Without a goal transition: KickoffBlackHoldDuration of
	 * DA_MatchFlow_Default. During one: long enough for the fade back to end when the transition uncovers the screen (cue Uncovered).
	 */
	UFUNCTION(BlueprintPure, Category = "Session|Match|Flow", meta = (ReturnDisplayName = "Seconds"))
	float GetKickoffBlackHold() const;

	/**
	 * Field players of a team (humans and bots, never the goalkeeper), in the order of the scoreboard: the first one is the outermost. The order stays
	 * the same when a human switches character. Empty before the roster is built. A player not received yet by a guest is skipped.
	 */
	UFUNCTION(BlueprintPure, Category = "Session|Match", meta = (ReturnDisplayName = "Players"))
	TArray<AWB_PlayerState*> GetFieldPlayers(int32 TeamIndex) const;

	/** Field player who holds the ball. None when the ball is free or in the hands of a goalkeeper. */
	UFUNCTION(BlueprintPure, Category = "Session|Match")
	AWB_PlayerState* GetBallCarrier() const { return BallCarrier; }

	/** Server only (UWB_TeamRosterComponent). Publishes the field players of both teams. */
	void SetFieldPlayers(const TArray<FWB_MatchFieldPlayer>& NewPlayers);

	/** Server only (UWB_TeamRosterComponent). Publishes the field player who holds the ball, None when there is none. */
	void SetBallCarrier(AWB_PlayerState* NewCarrier);

	/** Called after the list of field players changed (roster built, human joining or leaving), on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnFieldPlayersChanged OnFieldPlayersChanged;

	/** Called after the ball changed hands, on the server and the clients. NewCarrier: None when no field player holds it. */
	UPROPERTY(BlueprintAssignable, Category = "Session|Match")
	FWB_OnBallCarrierChanged OnBallCarrierChanged;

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
	void OnRep_LoadingOver();

	/** True once the loading is over for the match (IsLoadingOver). */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_LoadingOver, Category = "Session|Loading")
	bool bLoadingOver = true;

	/** Number of the session travel that brought the session here (GetSessionTravelId). */
	UPROPERTY(VisibleInstanceOnly, Replicated, Category = "Session|Loading")
	int32 SessionTravelId = 0;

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

	UFUNCTION()
	void OnRep_FieldPlayers();

	/** Field players of both teams, in the order of the scoreboard. */
	UPROPERTY(ReplicatedUsing = OnRep_FieldPlayers)
	TArray<FWB_MatchFieldPlayer> FieldPlayers;

	UFUNCTION()
	void OnRep_BallCarrier();

	/** Field player who holds the ball. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_BallCarrier, Category = "Session|Match")
	TObjectPtr<AWB_PlayerState> BallCarrier;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastCountdownStep(int32 StepsLeft, int32 Seed, int32 VariantIndex);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastKickoff(bool bMatchStart);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastGoal(int32 ScoringTeam, int32 Team0Score, int32 Team1Score, FVector_NetQuantize BallLocation, int32 Seed, int32 VariantIndex);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastBallOut(FVector_NetQuantize BallLocation, int32 Seed, int32 VariantIndex);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastGoalTransition(int32 ScoringTeam, FVector_NetQuantize BallLocation, int32 Seed, int32 VariantIndex);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastScreenFade(float ToAlpha, float Duration, FLinearColor Color);

	/** Versions drawn by the server, one per group (see FWB_MotionPick). Also carried by the event multicasts, which can arrive first. */
	UPROPERTY(Replicated)
	TArray<FWB_MotionPick> MotionPicks;

	/** Server only. Draws a version of Group with Seed, avoiding the last one (Avoid Repeat), stores it and returns its index (-1: none). */
	int32 DrawMotionVariant(FGameplayTag Group, int32 Seed);

	/** Stores the version drawn for Group (on the server, and on a client when an event carries it). */
	void SetMotionPick(FGameplayTag Group, int32 Index);

	/** Index stored for Group, -1 when none. */
	int32 GetMotionPickIndex(FGameplayTag Group) const;

	/** Server only. The flow now waits for the sequence of Group (version Index; -1: none, the step ends at the next frame). */
	void BeginMotionStep(FGameplayTag Group, int32 Index);

	/** Server only. The sequence is over (confirmed or fallback): waits the HoldAfterSequence of the group, then FinishMotionStep. */
	void EndMotionStep(bool bConfirmed);

	/** Server only. Ends the step and fires OnMotionStepFinished. */
	void FinishMotionStep();

	/** Server only. Stops waiting, without firing OnMotionStepFinished. */
	void CancelMotionStep();

	/** Server only. Game seconds to wait for RealSeconds of real time (sequences play on real time, timers run on game time). */
	float ToGameSeconds(float RealSeconds) const;

	/** Server only. Group of the sequence the flow waits for (empty: none). */
	FGameplayTag PendingMotionGroup;

	/** Server only. True once the sequence is over and the step only waits its hold. */
	bool bMotionStepEnding = false;

	/** Server only. Fallback delay, then hold, of the current step. */
	FTimerHandle MotionStepTimer;

	/** Server only. Team of the last goal (NotifyGoal), for the color of the goal transition. -1 before the first goal. */
	int32 LastGoalTeam = INDEX_NONE;

	/**
	 * Server only. Cover times of the goal transition being played, in real seconds since its start (cues Covered and Uncovered of the
	 * drawn version). Returns false, with a warning, when no transition plays or a cue is missing.
	 */
	bool GetGoalTransitionCover(float& OutCovered, float& OutUncovered) const;

	/** Stores the scores and fires OnMatchScoreChanged when they change. */
	void ApplyMatchScores(int32 Team0Score, int32 Team1Score);
};

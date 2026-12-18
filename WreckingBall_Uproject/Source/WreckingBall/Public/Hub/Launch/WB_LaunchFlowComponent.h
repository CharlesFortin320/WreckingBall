#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Match/WB_TeamDefinitionData.h"
#include "WB_LaunchFlowComponent.generated.h"

class AWB_PlayerState;
class UWB_MapInfo;

/** Answer of a player to a proposed match. */
UENUM(BlueprintType)
enum class EWB_LaunchVote : uint8
{
	/** No answer yet. */
	Pending,
	/** The player wants to play. */
	Accepted,
	/** The player refused: the launch is cancelled. */
	Refused
};

/** One human in the launch, with its choices. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_LaunchPlayer
{
	GENERATED_BODY()

	/** The player. None when it left during the draw (its map stays in the draw). */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	TObjectPtr<AWB_PlayerState> PlayerState = nullptr;

	/** Vote step: its answer. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	EWB_LaunchVote Vote = EWB_LaunchVote::Pending;

	/** Teams step: 0 (left), 1 (right), -1 = still in the middle. Written to the PlayerState when the match starts. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	int32 Team = -1;

	/** Maps step: the map in front of the player in its carousel. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	TObjectPtr<UWB_MapInfo> Map = nullptr;

	/** Teams step: ready. Maps step: map locked. Back to false at each new step. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	bool bReady = false;
};

/** Whole state of the launch, replicated in one property. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_LaunchState
{
	GENERATED_BODY()

	/** Current step (Hub.Launch.Step.*). Empty: no launch. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	FGameplayTag Step;

	/** The player who proposed the match. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	TObjectPtr<AWB_PlayerState> Proposer = nullptr;

	/** Every human of the session, in the order of the rows on screen. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	TArray<FWB_LaunchPlayer> Players;

	/** Color of team 0 and team 1: indices in Choosable Teams of the team definitions. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	TArray<int32> TeamColors;

	/** Server time at which the step ends. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	double StepEndTime = 0.0;

	/** Server time at which the 3-2-1 to the next step ends. 0: no 3-2-1 running. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	double CountdownEndTime = 0.0;

	/** The running 3-2-1 can still be stopped by a player who is no longer ready (B). */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	bool bCountdownCancellable = false;

	/** Draw step: index in Players of the winning entry. -1 before the draw. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	int32 WinnerIndex = -1;

	/** Map of the match, known from the draw on (at once for a lone player). */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	TObjectPtr<UWB_MapInfo> ChosenMap = nullptr;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnLaunchChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnLaunchStepChanged, FGameplayTag, NewStep);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnLaunchCancelled, FGameplayTag, Reason, AWB_PlayerState*, Player);

/**
 * The launch of a match from the hub (devis main-menu-hub lot L, rules HM-21 to HM-29), on AWB_HubGameState.
 * Vote -> Teams -> Maps -> Draw -> travel, with a 3-2-1 after each step. A lone player goes straight to Maps, then travels.
 * Only the server changes it, through the requests of UWB_PlayerRequestComponent; every machine reads the replicated state and its delegates.
 * From the proposal on, nobody can arrive any more and the stations are emptied. Settings: UWB_LaunchRulesData (DA_LaunchRules).
 */
UCLASS(ClassGroup = (WreckingBall))
class WRECKINGBALL_API UWB_LaunchFlowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_LaunchFlowComponent();

	// ---- Events (server and clients) ----

	/** Anything in the launch changed (answer, team, color, map, ready, 3-2-1): refresh the screen. */
	UPROPERTY(BlueprintAssignable, Category = "Launch")
	FWB_OnLaunchChanged OnLaunchChanged;

	/** The launch entered NewStep (Hub.Launch.Step.*). Empty tag: the launch is over (cancelled). Fired before OnLaunchChanged. */
	UPROPERTY(BlueprintAssignable, Category = "Launch")
	FWB_OnLaunchStepChanged OnLaunchStepChanged;

	/** The launch was cancelled. Reason: Hub.Launch.Cancel.*. Player: who refused, did not answer or left; may be None. */
	UPROPERTY(BlueprintAssignable, Category = "Launch")
	FWB_OnLaunchCancelled OnLaunchCancelled;

	// ---- Reading ----

	/** The launch component of the hub. None outside the hub. */
	UFUNCTION(BlueprintPure, Category = "Launch", meta = (WorldContext = "WorldContext"))
	static UWB_LaunchFlowComponent* GetLaunchFlow(const UObject* WorldContext);

	/** Whole state of the launch. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	const FWB_LaunchState& GetLaunchState() const { return State; }

	/** True from the proposal of a match until it is cancelled or the session travels. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	bool IsLaunching() const { return State.Step.IsValid(); }

	/** Row of PlayerState in the launch. Found is false when it is not part of it. */
	UFUNCTION(BlueprintPure, Category = "Launch", meta = (ReturnDisplayName = "Found"))
	bool FindLaunchPlayer(const AWB_PlayerState* PlayerState, FWB_LaunchPlayer& OutPlayer) const;

	/** Seconds left in the step, 0 when it is over. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	float GetStepTimeRemaining() const;

	/** True while the 3-2-1 to the next step runs. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	bool IsCountdownRunning() const { return State.CountdownEndTime > 0.0; }

	/** Seconds left in the 3-2-1, 0 when none runs. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	float GetCountdownRemaining() const;

	/** Number of players who chose Team (0 or 1). */
	UFUNCTION(BlueprintPure, Category = "Launch")
	int32 GetTeamCount(int32 Team) const;

	/** True when Team has no room left (MaxPlayersPerTeam of the session rules): its side is greyed. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	bool IsTeamFull(int32 Team) const;

	/** Most players in one team (MaxPlayersPerTeam of the session rules). 0 when the rules are missing. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	int32 GetTeamSize() const;

	/** Look chosen for Team (0 or 1): name and colors, from Choosable Teams of the team definitions. Found is false when there is none yet. */
	UFUNCTION(BlueprintPure, Category = "Launch", meta = (ReturnDisplayName = "Found"))
	bool GetLaunchTeamDefinition(int32 Team, FWB_TeamDefinition& OutDefinition) const;

	/** Teams step: true when MoveTeam would move Player in Direction. False when ready, at the end of the row or toward a full team. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	bool CanMoveTeam(const AWB_PlayerState* Player, int32 Direction) const;

	/** Number of players whose choice is Map: its chances in the draw. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	int32 GetMapVotes(const UWB_MapInfo* Map) const;

	/**
	 * Chances of every chosen map in one line, the most chosen first ("Bungalow 3 chances out of 6, Museum 2").
	 * @param FirstFormat Text of the first map: {Map}, {Votes} and {Total}.
	 * @param NextFormat Text of each other map, added after it: {Map}, {Votes} and {Total}.
	 */
	UFUNCTION(BlueprintPure, Category = "Launch")
	FText GetMapChancesText(FText FirstFormat, FText NextFormat) const;

	// ---- Server ----

	/** Server: Proposer proposes a match and counts as accepted. False when the hub is not free or a setting is missing. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Launch")
	bool ProposeMatch(AWB_PlayerState* Proposer);

	/** Server, Vote step: answer of Player. A refusal cancels the launch. An answer already given does not change. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Launch")
	void SubmitVote(AWB_PlayerState* Player, bool bAccept);

	/** Server, Teams step: moves Player one place left (Direction below 0) or right: team 0, middle, team 1. Refused toward a full team or when ready. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Launch")
	void MoveTeam(AWB_PlayerState* Player, int32 Direction);

	/** Server, Teams step: next or previous color of the team of Player (LB / RB). The color of the other team is skipped. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Launch")
	void CycleTeamColor(AWB_PlayerState* Player, int32 Direction);

	/** Server, Maps step: next or previous map in the carousel of Player. Refused once its map is locked. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Launch")
	void CycleMap(AWB_PlayerState* Player, int32 Direction);

	/** Server, Teams and Maps steps: Player is ready (A) or changes its mind (B), which also stops the 3-2-1 while the step has time left. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Launch")
	void SetReady(AWB_PlayerState* Player, bool bReady);

	/** Server: ends the launch and frees the hub. Reason: Hub.Launch.Cancel.*. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Launch")
	void CancelLaunch(FGameplayTag Reason, AWB_PlayerState* Player = nullptr);

	/** Server (the hub GameMode calls it): Player leaves the game. The others go on, unless it was the proposer of a running vote or nobody is left. */
	void HandlePlayerLeft(AWB_PlayerState* Player);

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_State();

	/** Tells every machine why the launch ends. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastCancelled(FGameplayTag Reason, AWB_PlayerState* Player);

	/** Server: fires the delegates here and sends the state to the clients now. */
	void CommitState();

	void EnterStep(FGameplayTag NewStep);
	void HandleStepTimeout();

	/** Starts the 3-2-1 when every player is ready (or has accepted). */
	void CheckAllDone();
	void StartCountdown(bool bCancellable);
	void StopCountdown();
	void HandleCountdownOver();

	/** Puts every player left in the middle in the team with the most room. */
	void PlaceUndecidedPlayers();
	void StartDraw();
	void TravelToChosenMap();

	/** Team of Row after one place in Direction: team 0, middle (-1), team 1. The same team when it cannot move. */
	int32 GetTeamAfterMove(const FWB_LaunchPlayer& Row, int32 Direction) const;

	/** Row of PlayerState, only on the server and when the launch is in Step. */
	FWB_LaunchPlayer* FindInStep(const AWB_PlayerState* PlayerState, const FGameplayTag& Step);
	double GetServerTime() const;
	bool IsServer() const;

	/** State of the launch (replicated). */
	UPROPERTY(ReplicatedUsing = OnRep_State)
	FWB_LaunchState State;

	/** Step at the last notification on this machine. */
	FGameplayTag NotifiedStep;

	/** End of the current step (server). */
	FTimerHandle StepTimer;

	/** End of the 3-2-1 (server). */
	FTimerHandle CountdownTimer;
};

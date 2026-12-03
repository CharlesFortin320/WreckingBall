#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AI/Team/WB_SoccerTeamTypes.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "AI/FieldPlayer/WB_FieldPlayerTypes.h"
#include "Match/FieldLayout/WB_FieldLayoutTypes.h"
#include "WB_TeamCoordinatorComponent.generated.h"

class ACharacter;
class APlayerController;
class AWB_SoccerAIController_Base;
class UWB_SoccerAIProfile;
class UWB_TeamGoalComponent;

/** What the coordinator decided for one field player of its team (devis IA champ, lot 2). Humans get a band too (they impose it), but no task. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_FieldMemberState
{
	GENERATED_BODY()

	/** The field player. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	TObjectPtr<APawn> Member = nullptr;

	/** True for a bot running BT_FieldPlayer, false for a human (or a bot of the old brain). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	bool bIsBot = false;

	/** Band given by the coordinator: the band the bot goes to (its role). A human: the band it stands in. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	EWB_FieldBand AssignedBand = EWB_FieldBand::None;

	/** Band the member stands in now (GetBandAt with its previous band, for the threshold margin). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	EWB_FieldBand CurrentBand = EWB_FieldBand::None;

	/** Zone of the member for its team; the neutral space keeps the previous Allied / Enemy zone (the mode is kept). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	EWB_FieldZone Zone = EWB_FieldZone::Neutral;

	/** Offensive task (team holds the ball). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	EWB_OffensiveTask OffensiveTask = EWB_OffensiveTask::None;

	/** Defensive task (allied zone). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	EWB_DefensiveTask DefensiveTask = EWB_DefensiveTask::None;

	/** Marking target: the enemy of its band. None when its band has no enemy. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	TObjectPtr<APawn> ChaseTarget = nullptr;

	/** Result of the SentinelWillBuild draw, made when the bot became Sentinel. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	bool bSentinelWillBuild = false;

	/** Scout: it has looked at the enemy goal since it became Scout (EnemyGoalSeen). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	bool bEnemyGoalSeen = false;

	/** Sentinel carrying a shield object to its goal: the object is not "in hands" for BT_Lancer (HeldObject stays empty) until the transport is interrupted. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "TeamCoordinator|FieldPlayer")
	bool bCarryingShield = false;

	/** World time before which an object search with no result is not tried again (SearchRetryDelay). */
	double SearchBlockedUntil = 0.0;

	/** World time of the last offensive task change (OffensiveTaskMinHoldTime). */
	double OffensiveTaskSince = 0.0;

	/** World time of the last band change of a bot. */
	double BandSince = 0.0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnTeamRolesChanged, int32, TeamIndex);

/**
 * Team manager of the phase F (devis NPC): the only one that decides the roles of its team (Attacker, Defender, Goalkeeper).
 * Two instances on BP_SoccerGamemode, one per team (TeamIndex). Omniscient: it reads every member, the opponents, the ball and the goals.
 * Roles (devis match 4v4): the goalkeeper of the Goalkeeper place keeps its role (never elected, never the Attacker nor the presser); the field places
 * of the match format may fix the other roles (4v4: Center = Attacker, Left / Right = Defenders). Without a fixed role (3v3): Attacker = the carrier when
 * the team holds the ball, else the member nearest to the ball; Defender = the rest. Legacy (format without dedicated goalkeeper): Goalkeeper = the member
 * nearest to its goal (team of 2 or more). On top of that, one bot always presses the opponent attacker. Hysteresis (AIProfile Team section) against flicker.
 * Humans get no order: their role is deduced from their position, and the bots are organized around them.
 * Each bot (AWB_SoccerAIController_Base) receives its role through SetTeamRole. Active only when AIProfile->bUseTeamRoles.
 */
UCLASS(Blueprintable, ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_TeamCoordinatorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_TeamCoordinatorComponent();

	/** Team managed by this coordinator: 0 = red, 1 = blue (same values as UWB_TeamGoalComponent::DefendingTeamIndex). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TeamCoordinator")
	int32 TeamIndex = 0;

	/** Bot tuning, Team section (DA_SoccerAIProfile_Default, the same asset as the bots). Required: empty, no role is given and a warning is logged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TeamCoordinator")
	TObjectPtr<UWB_SoccerAIProfile> AIProfile;

	/** Called after an evaluation changed a role, the press target or the team situation. */
	UPROPERTY(BlueprintAssignable, Category = "TeamCoordinator")
	FWB_OnTeamRolesChanged OnRolesChanged;

	/** Evaluates the roles now and sends them to the bots. bIgnoreHoldTime: skips RoleMinHoldTime (the distance margin still applies). */
	UFUNCTION(BlueprintCallable, Category = "TeamCoordinator")
	void EvaluateRoles(bool bIgnoreHoldTime = false);

	/** Situation of the team at the last evaluation. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator")
	EWB_TeamSituation GetSituation() const { return Situation; }

	/** Role of Member at the last evaluation. None when Member is not in the team. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator")
	EWB_SoccerRole GetRoleOf(const APawn* Member) const;

	/** First member holding Role at the last evaluation. None when nobody holds it. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator")
	APawn* GetMemberWithRole(EWB_SoccerRole Role) const;

	/** Every member and its role, at the last evaluation. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator")
	TArray<FWB_TeamRoleAssignment> GetAssignments() const { return Assignments; }

	/** Opponent attacker at the last evaluation: the Attacker of the other coordinator, else the opponent carrier, else the opponent nearest to the ball. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator")
	APawn* GetOpponentAttacker() const { return OpponentAttacker.Get(); }

	/** Coordinator of TeamIndex on the current GameMode. None when the GameMode has none. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator", meta = (WorldContext = "WorldContextObject"))
	static UWB_TeamCoordinatorComponent* GetTeamCoordinator(const UObject* WorldContextObject, int32 InTeamIndex);

	// ---- Field players of the 4v4 (devis IA champ, lot 2) ----

	/** GO of the kickoff (after 3, 2, 1): starts the kickoff branch of the field bots of both teams. Called by BP_SoccerGamemode (BeginMatch). */
	UFUNCTION(BlueprintCallable, Category = "TeamCoordinator|FieldPlayer", meta = (WorldContext = "WorldContextObject"))
	static void NotifyKickoffGo(const UObject* WorldContextObject);

	/** The kickoff taker ended its Dash (done or no opening in time): its KickoffChoice becomes Sprint, it now goes for the ball. */
	void NotifyKickoffDashDone(APawn* Taker);

	/** Sentinel (lot 8): starts or ends the transport of a shield object. While carrying, HeldObject stays empty (the object is not thrown by BT_Lancer). */
	void SetCarryingShield(APawn* Member, bool bCarrying);

	/** Sentinel (lot 8): its shield search found nothing, it becomes a Blocker (SentinelWillBuild false until it is Sentinel again). */
	void NotifySentinelSearchFailed(APawn* Member);

	/** An object search of Member found nothing: no new search before SearchRetryDelay. */
	void NotifySearchFailed(APawn* Member);

	/** True while Member may not start a new object search (SearchRetryDelay after a search with no result). */
	bool IsSearchBlocked(const APawn* Member) const;

	/** A bot started BT_FieldPlayer: the coordinator now decides for it and writes its Blackboard keys. */
	void RegisterFieldBot(AWB_SoccerAIController_Base* Bot);

	/** A bot stopped BT_FieldPlayer (unpossess). */
	void UnregisterFieldBot(AWB_SoccerAIController_Base* Bot);

	/** Evaluates bands, modes, zones and tasks of the field players and writes the Blackboard of each field bot. Trigger: what caused it (debug). */
	UFUNCTION(BlueprintCallable, Category = "TeamCoordinator|FieldPlayer")
	void UpdateFieldPlayers(EWB_AIEvalTrigger Trigger);

	/** What the coordinator decided for Member at the last evaluation. False when Member is not a field player of the team. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator|FieldPlayer")
	bool GetFieldMemberState(const APawn* Member, FWB_FieldMemberState& OutState) const;

	/** Every field player of the team and its decision, at the last evaluation. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator|FieldPlayer")
	TArray<FWB_FieldMemberState> GetFieldMemberStates() const { return FieldStates; }

	/** Asks a destruction token (Dash or kick into a wall) for Member. True when it holds one now (already or newly). */
	UFUNCTION(BlueprintCallable, Category = "TeamCoordinator|FieldPlayer")
	bool RequestDestructionToken(APawn* Member);

	/** Gives back the destruction token of Member (end of the destruction task). Safe when it has none. */
	UFUNCTION(BlueprintCallable, Category = "TeamCoordinator|FieldPlayer")
	void ReleaseDestructionToken(APawn* Member);

	/** Number of destruction tokens of the team (DestructionTokensPerTeam, or the count forced by AI.Coord.Tokens). */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator|FieldPlayer")
	int32 GetDestructionTokensMax() const;

	/** Members holding a destruction token. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator|FieldPlayer")
	TArray<APawn*> GetTokenHolders() const;

	/** A member Dashed into Wall without breaking it: past WallMaxDashesBeforeUnbreakable, the wall is remembered as unbreakable by the team. */
	UFUNCTION(BlueprintCallable, Category = "TeamCoordinator|FieldPlayer")
	void ReportWallDash(APawn* Member, AActor* Wall);

	/** Remembers Wall as unbreakable by the team at once (debug tools, provoked situation). Member: whose log gets the Reason. */
	void MarkWallUnbreakable(APawn* Member, AActor* Wall, const FString& Reason);

	/** True when the team remembers Wall as unbreakable. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator|FieldPlayer")
	bool IsWallKnownUnbreakable(const AActor* Wall) const;

	/** Walls the team remembers as unbreakable. */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator|FieldPlayer")
	TArray<AActor*> GetUnbreakableWalls() const;

	/** True while the kickoff branch is active (after the GO, until a team takes the ball). */
	UFUNCTION(BlueprintPure, Category = "TeamCoordinator|FieldPlayer")
	bool IsKickoffActive() const { return bKickoffActive; }

	/** Field players of the team (no goalkeeper), and the field players of the other team. */
	void GatherFieldPlayers(TArray<APawn*>& OutMembers, TArray<APawn*>& OutOpponents) const;

	/** The match ball (AIProfile->BallClass), searched again every BallSearchInterval while it is invalid. */
	AActor* GetBall();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TArray<FWB_TeamRoleAssignment> Assignments;

	EWB_TeamSituation Situation = EWB_TeamSituation::Defending;
	TWeakObjectPtr<APawn> OpponentAttacker;
	/** Bot pressing the opponent attacker, and since when (hysteresis). */
	TWeakObjectPtr<APawn> Presser;
	double PresserSince = 0.0;
	TWeakObjectPtr<AActor> CachedBall;
	double NextBallSearchTime = 0.0;
	FTimerHandle EvaluateTimer;
	bool bWarnedNoProfile = false;

	/** Timer tick: EvaluateRoles with the hold time. */
	void HandleTimer();

	UFUNCTION()
	void HandleBallPossessionChanged(AActor* Ball, AActor* NewPossessor, AActor* OldPossessor);

	UFUNCTION()
	void HandleCharacterSwitched(APlayerController* PlayerController, APawn* OldCharacter, APawn* NewCharacter);

	UFUNCTION()
	void HandleRosterCharacterAdded(APawn* Character, int32 InTeamIndex, int32 PlaceIndex);

	/** Players of InTeamIndex: the roster characters, else every pawn of that team with a UWB_PlayerStateComponent. */
	void GatherTeam(int32 InTeamIndex, TArray<APawn*>& OutPawns) const;

	/** Previous assignment of Member, or null. */
	const FWB_TeamRoleAssignment* FindPrevious(const APawn* Member) const;

	/**
	 * Hysteresis pick: the candidate with the smallest Score (cm), unless Previous (the last holder) is still a candidate and is not worse by more than
	 * RoleSwitchMargin, or still within RoleMinHoldTime since PreviousSince (unless bIgnoreHoldTime).
	 */
	APawn* PickWithHysteresis(const TArray<APawn*>& Candidates, APawn* Previous, double PreviousSince, TFunctionRef<double(const APawn*)> Score,
		double Now, bool bIgnoreHoldTime) const;

	/** True while Member cannot play (Down, Stunned, Disabled). */
	static bool IsIncapacitated(const APawn* Member);

	void DrawDebug() const;

	// ---- Field players (WB_TeamCoordinatorComponent_FieldPlayer.cpp) ----

	UPROPERTY(Transient)
	TArray<FWB_FieldMemberState> FieldStates;

	TArray<TWeakObjectPtr<AWB_SoccerAIController_Base>> FieldBots;
	TArray<TWeakObjectPtr<APawn>> TokenHolders;
	TMap<TWeakObjectPtr<AActor>, int32> WallDashCounts;
	TArray<TWeakObjectPtr<AActor>> UnbreakableWalls;
	TSet<TWeakObjectPtr<UObject>> BoundCommandComponents;

	FTimerHandle LightTimer;
	FTimerHandle SlowTimer;
	double NextBandDuplicateCheck = 0.0;
	bool bFieldStarted = false;

	/** Kickoff: active from the GO until a team takes the ball. */
	bool bKickoffActive = false;
	double KickoffStartTime = 0.0;
	TWeakObjectPtr<APawn> KickoffTaker;
	EWB_KickoffChoice KickoffChoice = EWB_KickoffChoice::None;

	/** Pass in flight toward a field bot of the team. */
	TWeakObjectPtr<APawn> PassReceiver;
	double PassTime = 0.0;

	/** The offensive tasks are given again at the next update (possession taken, pass). */
	bool bOffenseReassignPending = true;

	/** Zone of every character as seen by this team, from OnCharacterZoneChanged only (the neutral space keeps the previous zone). */
	TMap<TWeakObjectPtr<APawn>, EWB_FieldZone> KnownZones;

	/** Last band of every character (GetBandAt needs the previous band for its threshold margin). */
	TMap<TWeakObjectPtr<APawn>, EWB_FieldBand> KnownBands;

	/** Field layout whose zone event is bound. */
	TWeakObjectPtr<AActor> BoundFieldLayout;

	/** Zone of Character for this team: the last one received, else measured once (start). */
	EWB_FieldZone GetKnownZone(APawn* Character);

	/** Band of Character now, with its previous band. */
	EWB_FieldBand UpdateKnownBand(APawn* Character);

	/** Starts the field timers and binds the field events (first field bot). */
	void StartFieldPlayers();
	void StopFieldPlayers();

	void HandleLightTimer();
	void HandleSlowTimer();

	UFUNCTION()
	void HandleCharacterZoneChanged(ACharacter* Character, EWB_FieldZone NewZone, EWB_FieldZone PreviousZone, int32 ZoneTeamIndex);

	UFUNCTION()
	void HandlePassCommand(APawn* Receiver, FVector BallVelocity);

	/** Called from HandleBallPossessionChanged: ends the kickoff and the pass, gives the offensive tasks again. */
	void OnFieldPossessionChanged(AActor* NewPossessor);

	/** Kickoff GO for this team: taker and KickoffChoice draw. */
	void StartKickoff();

	FWB_FieldMemberState* FindFieldState(const APawn* Member);

	/** Bands: humans impose theirs, bots keep theirs; conflicts and free bands go to the bot with the shortest NavMesh path. */
	void AssignBands(const TArray<APawn*>& Members, bool bCheckDuplicates);

	/** Offensive tasks (at the possession and at each pass, with the hold time) and defensive tasks (allied zone). */
	void AssignTasks(const TArray<APawn*>& Members, APawn* Carrier, bool bTeamHasBall, bool bReassignOffense);

	/** Marking target of each member: the enemy of its band, nearest first. */
	void AssignTargets(const TArray<APawn*>& Opponents);

	/** Writes the Blackboard keys of one field bot (the light measures, and the slow ones when bSlow). */
	void WriteBotKeys(AWB_SoccerAIController_Base* Bot, const FWB_FieldMemberState& State, const TArray<APawn*>& Members, const TArray<APawn*>& Opponents,
		AActor* Ball, APawn* Carrier, EWB_AIEvalTrigger Trigger, bool bSlow);

	/** Writes a coordinator decision in the log of the debug tools (bot of Member). */
	void LogDecision(APawn* Member, const FString& Text) const;
};

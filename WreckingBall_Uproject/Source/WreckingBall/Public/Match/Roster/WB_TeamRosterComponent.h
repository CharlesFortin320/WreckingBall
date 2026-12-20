#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "AI/Team/WB_SoccerTeamTypes.h"
#include "Match/Roster/WB_TeamRosterTypes.h"
#include "WB_TeamRosterComponent.generated.h"

class AWB_SoccerAIController_Base;
class AWB_PlayerState;
class AWB_TeamSpawnPoint;
class APlayerController;
class UWB_MatchFormatData;
class UWB_TeamRosterProfile;
class UWB_PlayerCommandComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWB_OnRosterCharacterAdded, APawn*, Character, int32, TeamIndex, int32, PlaceIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnRosterCharacterRemoving, APawn*, Character);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWB_OnRosterCharacterSwitched, APlayerController*, PlayerController, APawn*, OldCharacter, APawn*, NewCharacter);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnRosterBotsToggled, bool, bBotsActive, int32, BotCount);

/**
 * The match roster (devis match 3v3, lot A; devis match 4v4). Added to BP_SoccerGamemode.
 * At kickoff, each team gets the places of the match format (GetMatchFormat: 4v4 = Center, Left, Right + Goalkeeper; 3v3 = Center, Left + Goalkeeper):
 * the humans (P1 = gamepad 1 + keyboard, P2..P4 = gamepads 2..4) take the field places of their team in ID order (Center first), bots
 * (BotControllerClass, each with its own AWB_PlayerState) fill the rest. The Goalkeeper place is always a bot goalkeeper (AI.ForcedRole.Goalkeeper):
 * no switch, pass, carrier rule or late join ever gives it to a human.
 * Each character keeps its place: it appears there at kickoff and after each goal (field places: AWB_TeamSpawnPoint; Goalkeeper: UWB_GoalkeeperSpawnComponent
 * on its goal; else a fallback around the origin or in front of the goal).
 * A human switches to a teammate bot, or passes and takes the receiver, with SwitchOrPass. The bots stay still until ToggleBots
 * unless RosterProfile->bStartBotsOnPlay.
 * Gyms (devis gym-camera-p1): SetSlotComposition replaces the format places by a list of places (team, control, forced role, place);
 * RebuildRoster applies a new composition during the match. Off by default: without a composition, the match roster follows the format.
 */
UCLASS(Blueprintable, ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_TeamRosterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_TeamRosterComponent();

	/** Roster settings (DA_TeamRoster_Default). Required: empty, BuildRoster and SwitchOrPass are refused and a warning is logged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TeamRoster")
	TObjectPtr<UWB_TeamRosterProfile> RosterProfile;

	/** Controller class of the bot characters (BP_SoccerAIController, which holds the AI profile). Required to spawn the bots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TeamRoster")
	TSubclassOf<AWB_SoccerAIController_Base> BotControllerClass;

	/** Shows a short on-screen message when the bots are toggled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bShowMessages = true;

	/** Called for each character that joins the roster (BuildRoster, then each human added). Add it to the match lists here. */
	UPROPERTY(BlueprintAssignable, Category = "TeamRoster")
	FWB_OnRosterCharacterAdded OnRosterCharacterAdded;

	/** Called just before a character leaves the match and is destroyed (a human's spare pawn replaced in AddHumanCharacter). Remove it from the match lists here. */
	UPROPERTY(BlueprintAssignable, Category = "TeamRoster")
	FWB_OnRosterCharacterRemoving OnRosterCharacterRemoving;

	/** Called after a human switched character (SwitchOrPass, SwitchToCharacter). OldCharacter is now driven by a bot. */
	UPROPERTY(BlueprintAssignable, Category = "TeamRoster")
	FWB_OnRosterCharacterSwitched OnCharacterSwitched;

	/** Called after the bots were turned on or off. BotCount: number of characters driven by a bot. */
	UPROPERTY(BlueprintAssignable, Category = "TeamRoster")
	FWB_OnRosterBotsToggled OnBotsToggled;

	/** Creates a local player for each connected gamepad 2 to 4 that has none yet (P1 always exists: gamepad 1 + keyboard). Call before the teams are registered. Returns the number of players created. */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	int32 CreateGamepadPlayers();

	/**
	 * Builds the roster once the teams of the local players are registered (their AWB_PlayerState): humans first in ID order,
	 * then one bot character per free place, then everyone to its place. Bots start paused unless RosterProfile->bStartBotsOnPlay.
	 * Returns false when the roster cannot be built (warning in the log).
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	bool BuildRoster();

	/**
	 * Format of the match: the override (SetMatchFormatOverride), else RosterProfile->DefaultMatchFormat. None (warning once) when both are empty.
	 * Gives the places of each team (without a slot composition) and the role of each place.
	 */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Format")
	UWB_MatchFormatData* GetMatchFormat() const;

	/**
	 * Debug and gyms: uses Format instead of RosterProfile->DefaultMatchFormat (None: back to the default). Takes effect at the next BuildRoster
	 * or RebuildRoster; the place roles change at once.
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster|Format")
	void SetMatchFormatOverride(UWB_MatchFormatData* Format);

	/** Place of a roster character (Match.Place.*). Empty when Character is not in the roster. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Format")
	FGameplayTag GetCharacterPlaceTag(const APawn* Character) const;

	/** True for the goalkeeper of a team: the character of the Goalkeeper place, or of a gym place forced to AI.ForcedRole.Goalkeeper. Never driven by a human. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Format")
	bool IsGoalkeeper(const APawn* Character) const;

	/** Role given by the place of Character in the match format: Attacker / Defender (4v4), Goalkeeper, or None (the coordinator decides). */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Format")
	EWB_SoccerRole GetPlaceRoleOf(const APawn* Character) const;

	/** Goalkeeper of TeamIndex (see IsGoalkeeper). None when the team has none. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Format")
	APawn* GetGoalkeeperOfTeam(int32 TeamIndex) const;

	/**
	 * Gyms: the next BuildRoster (or RebuildRoster) uses Slots instead of the places of the match format. Places Gym.Control.Player
	 * go to the local players in ID order (no player left: a bot, with a warning); a local player without a place gets no character (warning).
	 * bInStartBotsOnPlay replaces RosterProfile->bStartBotsOnPlay. Does not rebuild by itself.
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster|Composition")
	void SetSlotComposition(const TArray<FWB_RosterSlot>& Slots, bool bInStartBotsOnPlay);

	/** Goes back to the match rule (the places of the match format) for the next BuildRoster or RebuildRoster. */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster|Composition")
	void ClearSlotComposition();

	/** True while a slot composition is set (SetSlotComposition). */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Composition")
	bool IsUsingSlotComposition() const { return bUseSlotComposition; }

	/**
	 * Removes every bot character (OnRosterCharacterRemoving first), then builds the roster again (current composition, or the match rule) and puts
	 * everyone back to its place, without reloading the map. The humans keep their PlayerController; one without a character gets a new one.
	 * Returns false when the roster cannot be built (warning in the log).
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster|Composition")
	bool RebuildRoster();

	/** Changes the forced role (AI.ForcedRole.*, empty = normal roles) of the place SlotIndex of the composition, at once, without rebuilding. Returns false when there is no such place. */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster|Composition")
	bool SetSlotForcedRole(int32 SlotIndex, FGameplayTag ForcedRole);

	/** Character of the place SlotIndex of the composition. None without a composition, or when the place has no character. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Composition")
	APawn* GetCharacterAtSlot(int32 SlotIndex) const;

	/** Forced role (AI.ForcedRole.*) of Character: AI.ForcedRole.Goalkeeper on the Goalkeeper place, else the forced role of its place in the composition. Empty otherwise. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster|Composition")
	FGameplayTag GetForcedRoleOf(const APawn* Character) const;

	/** True once BuildRoster succeeded. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster")
	bool IsRosterBuilt() const { return bBuilt; }

	/** Moves every character back to its place and stops it (kickoff after a goal). */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	void ResetCharactersToPlaces();

	/**
	 * Restart after the ball went out of bounds: moves every character to its kickoff place, the whole formation shifted so that
	 * the kickoff ball location (BP_KickoffPoint) lands on BallLocation, then stops it. The goalkeepers go back to their goal, not shifted. Each place is put back on the NavMesh
	 * (else on the floor below), so a shifted place that falls in a wall or outside the arena still gets a reachable spot.
	 * Characters keep their kickoff facing.
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	void ResetCharactersAroundBall(FVector BallLocation);

	/**
	 * The switch / pass button of PlayerController. Without the ball: takes the teammate bot pointed by the stick (nearest when the stick is at rest).
	 * With the ball: passes toward the stick (UWB_PlayerCommandComponent::RequestDirectionalPass: aim assist, or a free pass); when a bot drives the receiver, PlayerController takes it as soon as it catches the ball
	 * (the pass is cancelled if someone else catches it first). Pressed again while the pass travels: takes the receiver at once.
	 * Never an opponent, never another human's character, never the goalkeeper (a pass to the goalkeeper leaves without a switch).
	 * Refused during RosterProfile->SwitchCooldown after the last switch or pass.
	 * RosterProfile->bSprintOnHold: the press also starts the sprint timer (sprint after SprintHoldTime), and without the ball the switch waits
	 * for a short tap (ReleaseSwitchOrPass). Returns true when a switch, a pass or a pass charge happened (or, with bSprintOnHold, the press was taken).
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	bool SwitchOrPass(APlayerController* PlayerController);

	/**
	 * Release of the switch / pass button: sends the pass charged since SwitchOrPass (UWB_PassProfile::bUseChargedPass), toward the stick at
	 * release, faster the longer the button was held. RosterProfile->bSprintOnHold: also stops the sprint started by the hold, and without
	 * the ball, a tap shorter than SprintHoldTime switches character. Returns true when a pass left or a switch happened.
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	bool ReleaseSwitchOrPass(APlayerController* PlayerController);

	/** Gives Target (a teammate driven by a bot, not the goalkeeper) to PlayerController; the bot takes the character PlayerController leaves, which keeps its state. Returns true on success. */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	bool SwitchToCharacter(APlayerController* PlayerController, APawn* Target);

	/** Turns the bots on or off. Returns the new state. */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	bool ToggleBots();

	/** On: every bot character plays. Off: they stand still (their brain is paused). */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	void SetBotsActive(bool bActive);

	/** True while the bots play. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster")
	bool AreBotsActive() const { return bBotsActive; }

	/** Number of roster characters driven by a bot. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster")
	int32 GetBotCount() const;

	/**
	 * A local player joined during the match (its team is registered): it takes the bot field character with the highest place of its team (never the goalkeeper),
	 * and the pawn the GameMode gave it is destroyed (OnRosterCharacterRemoving first). Returns false when its team has no bot left.
	 */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	bool AddHumanCharacter(APlayerController* PlayerController);

	/** A local player leaves: a new bot takes its roster character, which stays in the match. Returns false when Character is not in the roster. */
	UFUNCTION(BlueprintCallable, Category = "TeamRoster")
	bool ReleaseHumanCharacter(APawn* Character);

	/** Every roster character, team 0 first. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster")
	TArray<APawn*> GetRosterCharacters() const;

	/** Team and place of a roster character (PlaceIndex: 0 = Center, 1 = Left, 2 = Right, 3 = Goalkeeper). Returns false when Character is not in the roster. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster", meta = (ReturnDisplayName = "Found"))
	bool GetCharacterPlace(const APawn* Character, int32& TeamIndex, int32& PlaceIndex) const;

	/** Roster component of the current GameMode. None when the GameMode has none. */
	UFUNCTION(BlueprintPure, Category = "TeamRoster", meta = (WorldContext = "WorldContextObject"))
	static UWB_TeamRosterComponent* GetTeamRoster(const UObject* WorldContextObject);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Passes the ball of Pawn toward Direction at Charge (RequestDirectionalPass), then records the switch time and the pending pass to a bot. */
	bool PassToward(APlayerController* PlayerController, APawn* Pawn, UWB_PlayerCommandComponent* Commands, const FVector& Direction, float Charge);

	/** A pass of a human toward a bot teammate, waiting for the receiver to catch the ball. */
	struct FPendingPass
	{
		TWeakObjectPtr<APlayerController> PlayerController;
		TWeakObjectPtr<APawn> Receiver;
		TWeakObjectPtr<AActor> Ball;
	};
	TArray<FPendingPass> PendingPasses;

	/** Per team: the human who held the ball last (chooses who takes a bot carrier when the team has several humans). */
	TMap<int32, TWeakObjectPtr<APlayerController>> LastHumanHolders;

	/** Human of TeamIndex who should take a bot carrier: the last human holder of the team, else the nearest to Near. None when the team has no human. */
	APlayerController* FindHumanForTeam(int32 TeamIndex, const APawn* Near) const;

	/**
	 * Called on each possession change. Ends a pending pass (the passer takes the receiver, or the pass is cancelled on an interception),
	 * then, with RosterProfile->bTakeBotCarrier, gives a bot teammate who takes the ball to a human of its team.
	 */
	UFUNCTION()
	void HandleBallPossessionChanged(AActor* Ball, AActor* NewPossessor, AActor* OldPossessor);

	struct FRosterEntry
	{
		TWeakObjectPtr<APawn> Character;
		int32 TeamIndex = -1;
		/** 0 = Center, 1 = Left, 2 = Right, 3 = Goalkeeper (PlaceIndexOf). */
		int32 PlaceIndex = 0;
		/** Index in CompositionSlots (-1: match rule, no composition). */
		int32 SlotIndex = INDEX_NONE;
		/** Place (Match.Place.*). */
		FGameplayTag Place;
	};
	TArray<FRosterEntry> Entries;

	/** Field players in the order of the scoreboard (AWB_GameState_Base::GetFieldPlayers). The order is set by BuildRoster, then kept. */
	struct FFieldSlot
	{
		int32 TeamIndex = -1;
		TWeakObjectPtr<AWB_PlayerState> Player;
	};
	TArray<FFieldSlot> ScoreboardSlots;

	/** Ball in the hands of a player, and that player (last possession change). */
	TWeakObjectPtr<AActor> HeldBall;
	TWeakObjectPtr<APawn> BallHolder;

	/** Sends the field players to the GameState. A new player takes the slot of the one who left its team. */
	void PublishFieldPlayers();

	/** Sends the player who drives BallHolder to the GameState (None for a goalkeeper). Call it when the ball or a character changes hands. */
	void PublishBallCarrier();

	bool bBuilt = false;
	bool bBotsActive = false;

	/** Format set by SetMatchFormatOverride (None: RosterProfile->DefaultMatchFormat). */
	UPROPERTY(Transient)
	TObjectPtr<UWB_MatchFormatData> MatchFormatOverride;

	mutable bool bWarnedNoFormat = false;

	/** Slot composition of the gyms (SetSlotComposition). */
	bool bUseSlotComposition = false;
	bool bCompositionStartBotsOnPlay = false;
	TArray<FWB_RosterSlot> CompositionSlots;

	/** BuildRoster with the match rule: the places of the match format on each team. Returns false without a format. */
	bool BuildFromFormat(AWB_TeamSpawnPoint* SpawnPoints[2]);

	/** Index of a place for the ordering and OnRosterCharacterAdded: 0 = Center, 1 = Left, 2 = Right, 3 = Goalkeeper, 4 = unknown. */
	static int32 PlaceIndexOf(const FGameplayTag& Place);

	/** Fallback circle of a field place: its rank among the field places of TeamIndex (format, or composition), and their number. */
	void GetFieldRank(int32 TeamIndex, const FGameplayTag& Place, int32& OutRank, int32& OutCount) const;

	/** Fallback point of the goalkeeper of TeamIndex: GoalkeeperFallbackDistance in front of its goal. False when the team has no goal. */
	bool ComputeGoalkeeperFallback(int32 TeamIndex, FVector& OutFloor, FRotator& OutRotation) const;

	/** BuildRoster with CompositionSlots. */
	void BuildFromSlots(AWB_TeamSpawnPoint* SpawnPoints[2]);

	/** Gives PlayerController a new character (GameMode Default Pawn Class) at Location when it has none. Returns its pawn. */
	APawn* EnsureHumanPawn(APlayerController* PlayerController, const FVector& Location, const FRotator& Rotation);

	/** Removes the character of PlayerController from the match (OnRosterCharacterRemoving, then destroyed). The view stays on the shared camera. */
	void RemoveHumanPawn(APlayerController* PlayerController);
	int32 SpawnedBotCount = 0;

	/** World time of the last switch or pass, per player. */
	TMap<TWeakObjectPtr<APlayerController>, double> LastSwitchTimes;

	/** RosterProfile->bSprintOnHold: the switch / pass button held by a player, between SwitchOrPass and ReleaseSwitchOrPass. */
	struct FHeldSwitchButton
	{
		double PressTime = 0.0;
		FTimerHandle SprintTimer;
		/** Character whose sprint the hold started (stopped on release, even after a switch). None while not sprinting. */
		TWeakObjectPtr<APawn> SprintingPawn;
	};
	TMap<TWeakObjectPtr<APlayerController>, FHeldSwitchButton> HeldSwitchButtons;

	/** Switch part of SwitchOrPass: takes the receiver of a pending pass, else the teammate bot pointed by the stick. Records the switch time. */
	bool SwitchToPointedTeammate(APlayerController* PlayerController, APawn* Pawn, double Now);

	/** Hold timer of the switch / pass button: starts the sprint of PlayerController's character (UWB_PlayerCommandComponent::SetSprinting). */
	void StartHeldSprint(TWeakObjectPtr<APlayerController> PlayerController);

	mutable bool bWarnedNoProfile = false;

	/** True when RosterProfile is set (warning once otherwise). */
	bool HasProfile() const;

	/** Spawns a bot controller of TeamIndex with its own PlayerState, paused when the bots are off. */
	AWB_SoccerAIController_Base* SpawnBot(int32 TeamIndex, const FVector& Location, const FRotator& Rotation);

	/** Spawns a character driven by a new bot at the place Place of TeamIndex. */
	APawn* SpawnBotCharacter(int32 TeamIndex, const FGameplayTag& Place, AWB_TeamSpawnPoint* SpawnPoint);

	/**
	 * Floor point and facing of a place. Field places: the spawn point place, else the fallback circle. Goalkeeper: the UWB_GoalkeeperSpawnComponent
	 * of its goal, else in front of the goal, else the fallback circle.
	 */
	void ComputePlace(int32 TeamIndex, const FGameplayTag& Place, const AWB_TeamSpawnPoint* SpawnPoint, FVector& OutFloor, FRotator& OutRotation) const;

	/** Fallback place: side by side on a circle around the origin, on the team's own half, projected on the NavMesh, facing the center. */
	void ComputeFallbackPlace(int32 TeamIndex, int32 Rank, int32 Count, FVector& OutFloor, FRotator& OutRotation) const;

	/** Teleports Character to a place and stops it. Offset (flat) shifts the place; a shifted place is put back on the NavMesh or the floor. */
	void PlaceCharacter(APawn* Character, int32 TeamIndex, const FGameplayTag& Place, const AWB_TeamSpawnPoint* SpawnPoint, const FVector& Offset = FVector::ZeroVector) const;

	/** Moves Point onto the NavMesh (search box SideExtent wide), else onto the floor below it. Returns false when neither was found (Point unchanged). */
	bool ProjectToFloor(FVector& Point, float SideExtent) const;

	/** Moves every character to its place (shifted by Offset) and resets the bots' Dash cooldown. */
	void PlaceAllCharacters(const FVector& Offset);

	/** Spawn point of each team (warning when a team has none). */
	void FindSpawnPoints(AWB_TeamSpawnPoint*& OutRed, AWB_TeamSpawnPoint*& OutBlue) const;

	const FRosterEntry* FindEntry(const APawn* Character) const;

	void ShowMessage(const FString& Message) const;
};

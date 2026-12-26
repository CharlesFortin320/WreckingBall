#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_GameMode_Base.generated.h"

class AWB_GameState_Base;
class UWB_BallType;

/**
 * Base GameMode of the hub and the match (devis fondations-hub, D1): parent of AWB_HubGameMode and BP_SoccerGamemode (so GM_Gym too).
 * Sets the project PlayerState (AWB_PlayerState) and GameState (AWB_GameState_Base), keeps the human cap of the session and the arrival lock,
 * and refuses a network client beyond them.
 * Travel (lot 6): TravelToMatch and ReturnToHub use the seamless travel through TransitionMap (DA_SessionRules_Default), so the
 * PlayerStates (team, look, chosen ball) survive. The URL option tells the new GameMode where the players come from (IsArrivedFromHub).
 * Derives from AGameModeBase (not AGameMode): the match keeps its own phases (Match.Phase.*).
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_GameMode_Base : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWB_GameMode_Base();

	/** The GameState of the session, as the project class. None when the GameState Class is not an AWB_GameState_Base. */
	UFUNCTION(BlueprintPure, Category = "Session")
	AWB_GameState_Base* GetSessionGameState() const;

	/** True when no player may arrive any more (a match was proposed, or the session travels). */
	UFUNCTION(BlueprintPure, Category = "Session")
	bool IsJoinLocked() const;

	/** Locks or unlocks the arrivals (replicated through the GameState). */
	UFUNCTION(BlueprintCallable, Category = "Session")
	void SetJoinLocked(bool bLocked);

	/**
	 * True when one more human may arrive: the arrivals are not locked and the session holds fewer humans than MaxHumansPerSession
	 * (DA_SessionRules_Default). False, with a warning, when the session rules are missing.
	 */
	UFUNCTION(BlueprintPure, Category = "Session")
	bool CanAcceptNewHuman() const;

	/** Refuses a network client when CanAcceptNewHuman is false (local players are checked by UWB_LocalPlayersSubsystem). */
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;

	/**
	 * Called by AWB_PlayerController when its player leaves (local player removed or network disconnection) while it still has a pawn.
	 * Return true to take the departure: the pawn is released and this GameMode destroys it later (the hub fades it out first).
	 * False (default): the engine behavior is kept (the match is unchanged).
	 */
	virtual bool HandlePawnLeaving(AController* Exiting, APawn* LeavingPawn) { return false; }

	/**
	 * Server only. Leaves for the match MapName (long package name such as /Game/Level/Game/Lv_000/Lv_000, or a map name): locks the
	 * arrivals, splits the humans into teams (D4, AssignHumanTeams), then seamless travel through TransitionMap. False, with a warning,
	 * when the session rules are missing or the map is not found. Debug: WB.Hub.TravelToMatch <Map>. The match launch uses TravelToLaunchedMatch.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Travel")
	bool TravelToMatch(const FString& MapName);

	/**
	 * Server only (UWB_LaunchFlowComponent calls it). Like TravelToMatch, but the teams are already in the PlayerStates. TeamColors: color of
	 * team 0 and team 1 (indices in Choosable Teams of the team definitions), given to the GameState of the match (GetTeamColors).
	 */
	bool TravelToLaunchedMatch(const FString& MapName, const TArray<int32>& TeamColors);

	/**
	 * Server only. Rematch: plays the same map again, with the same teams and the same team colors (seamless travel).
	 * False, with a warning, when this map was not reached from the hub. Debug: WB.Match.Replay.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Travel")
	bool ReplayMatch();

	/**
	 * Server only. Goes back to HubMap (DA_SessionRules_Default) at the end of a match, by seamless travel: every human appears in the house (D5).
	 * False, with a warning, when the session rules or HubMap are missing. Debug: WB.Match.ReturnToHub.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Session|Travel")
	bool ReturnToHub();

	/** True when this map was reached from the hub (TravelToMatch): the PlayerStates already hold team, look and ball. False: Legacy start (old menu, direct PIE). */
	UFUNCTION(BlueprintPure, Category = "Session|Travel")
	bool IsArrivedFromHub() const { return bArrivedFromHub; }

	/** True when this map was reached from a match (ReturnToHub). */
	UFUNCTION(BlueprintPure, Category = "Session|Travel")
	bool IsArrivedFromMatch() const { return bArrivedFromMatch; }

	/**
	 * Ball of the match, the only place that decides it: one of the balls chosen by the humans, with equal chances.
	 * From the hub: the ChosenBall of the PlayerStates. Legacy start: the choices of the old menu slots (UWB_BallSelectionSubsystem).
	 * None when nobody has chosen (the caller then uses its default ball).
	 */
	UFUNCTION(BlueprintCallable, Category = "Session|Ball")
	UWB_BallType* PickMatchBallType() const;

	/**
	 * Look of a match bot: a preset drawn from BotLookPresets (DA_SessionRules_Default), or DefaultPlayerLook when the list is empty
	 * (a random look needs the look content of H7).
	 */
	UFUNCTION(BlueprintCallable, Category = "Session|Look")
	FWB_PlayerLook PickBotLook() const;

	// ---- Loading (devis loading-screen, lot 4) ----

	/** Server only (AWB_PlayerController::ServerReportLoadProgress). While this map waits for its players: the player's card goes to Loading with Percent. */
	void ReportPlayerLoadProgress(AController* Player, int32 Percent);

	/**
	 * Server only (AWB_PlayerController::ServerReportArrived). While this map waits for its players and TravelId is the trip of this map: the
	 * player's machine has the map (card Loading 100). Such a player is never disconnected by the wait timeout.
	 */
	void ReportPlayerArrived(AController* Player, int32 TravelId);

	/**
	 * Server only (AWB_PlayerController::ServerReportLoaded). While this map waits for its players and TravelId is the trip of this map: the
	 * player's machine shows its first complete image, he is Ready; OnAllPlayersLoaded when he was the last one. A report of another trip is ignored.
	 */
	void ReportPlayerLoaded(AController* Player, int32 TravelId);

	/** True while this map waits for the humans brought by a session travel (until AWB_GameState_Base::AreAllPlayersLoaded). */
	UFUNCTION(BlueprintPure, Category = "Session|Loading")
	bool IsWaitingForPlayers() const { return bWaitingForPlayers; }

	virtual void Logout(AController* Exiting) override;

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void InitGameState() override;

	/** The PlayerStates of the bots do not travel: each match makes its own bots, and the hub has none (HM-09). */
	virtual void GetSeamlessTravelActorList(bool bToTransition, TArray<AActor*>& ActorList) override;

protected:
	/**
	 * A match map has no PlayerStart (the direct PIE starts at the editor camera, the roster then places everyone): a player brought by the
	 * travel appears at the AWB_TeamSpawnPoint of its team instead of the world origin. A PlayerStart, when the map has one, is kept.
	 */
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/**
	 * At an AWB_TeamSpawnPoint (on the floor) the pawn is raised by its capsule half height and pushed aside when another player stands there.
	 * Any other start (PlayerStart, hub front door): the engine behavior.
	 */
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;

	/**
	 * D4, for a travel without the match launch (TravelToMatch): the humans are split in turn (team 0, team 1, team 0...) in arrival order, at most MaxPlayersPerTeam
	 * per team, and the result is written once to AWB_PlayerState.Team. Everything else reads the PlayerState.
	 */
	void AssignHumanTeams();

	/** Seamless travel to the long package name MapPath with the URL options WBFrom=From and WBColors=TeamColors. Sets the engine transition map from the session rules. */
	bool StartSessionTravel(const FString& MapPath, const TCHAR* From, const TArray<int32>& TeamColors = TArray<int32>());

private:
	/**
	 * Map reached by a session travel: the GameState waits for every human (AreAllPlayersLoaded false) until each one is Ready, or until
	 * MaxWaitTime (DA_LoadingScreen_Default). Without the Data Asset: a warning and no wait.
	 */
	void StartWaitingForPlayers();

	/** Ends the wait when no human is still Connecting or Loading. */
	void CheckAllPlayersLoaded();

	/**
	 * MaxWaitTime ran out. A network human who never reached the map is Dropped and disconnected (the match replaces him by a bot); one who
	 * reached it is let in (Ready). A human of the server's machine is never forced: the wait goes on until this machine is image ready
	 * (its loading screen offers to wait again or to go back to the hub when it stalls).
	 */
	void HandleLoadWaitTimeout();

	/** Ends the wait: AreAllPlayersLoaded becomes true on every machine, then IsLoadingOver once the loading screen of the server has faded out. */
	void FinishWaitingForPlayers();

	/** The loading screen of the server faded out after the wait: the loading is over (AWB_GameState_Base::IsLoadingOver). */
	UFUNCTION()
	void HandleServerLoadingScreenHidden();

	/** True while this map waits for its players. */
	bool bWaitingForPlayers = false;

	/** MaxWaitTime of the wait. */
	FTimerHandle LoadWaitTimer;

	/** Set by InitGame from the URL option WBFrom=Hub. */
	bool bArrivedFromHub = false;

	/** Set by InitGame from the URL option WBColors, then given to the GameState by InitGameState. */
	TArray<int32> LaunchedTeamColors;

	/** Set by InitGame from the URL option WBFrom=Match. */
	bool bArrivedFromMatch = false;

	/** Set by InitGame from the URL option WBTravel: number of the session travel that brought the session here (0: none). */
	int32 SessionTravelId = 0;

	/** Players whose machine has reported the map (ReportPlayerArrived) during this wait. */
	TSet<TWeakObjectPtr<AController>> ArrivedPlayers;
};

#pragma once

#include "CoreMinimal.h"
#include "Session/WB_GameMode_Base.h"
#include "WB_HubGameMode.generated.h"

class AWB_HubEntryPoint;
class AWB_HubGameState;
class AWB_PlayerState;

/**
 * GameMode of the hub, the house (devis fondations-hub): base of BP_HubGameMode. Uses AWB_HubGameState.
 * - P1 of the host appears in the house (PlayerStart).
 * - Any other player (local or network client) appears at the AWB_HubEntryPoint: Hub.Presence.Entering (its inputs are blocked on its machine),
 *   "Ding dong!" on every machine, then after EntryAnnounceDelay a forced Dash toward the arrival anchor; after EntryDashDuration, a walk
 *   to the anchor on the player's machine (AWB_PlayerController::ClientWalkToEntryAnchor); on arrival (or after EntryWalkMaxDuration),
 *   Hub.Presence.Present.
 * - A leaving player (local or network): Hub.Presence.Leaving, its character fades out over LeaveFadeDuration, then is destroyed. No bot.
 * - Back from a match (seamless travel, D5): every travelled player appears in the house (PlayerStarts), present at once, no door, no "Ding dong!".
 * - Welcome (option bStartWithWelcome, devis main-menu-hub lot A): at game start the hub is in Hub.Phase.Welcome, P1 has no character yet and
 *   sees the AWB_HubWelcomeCamera; the welcome UI calls EndWelcome once the logo is over, then P1 appears in the house. Never after a match.
 * Timings: DA_SessionRules_Default.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_HubGameMode : public AWB_GameMode_Base
{
	GENERATED_BODY()

public:
	AWB_HubGameMode();

	/** The GameState of the hub. None when the GameState Class is not an AWB_HubGameState. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	AWB_HubGameState* GetHubGameState() const;

	/** The front door of this map (first AWB_HubEntryPoint found). None, with a warning, when the map has none. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	AWB_HubEntryPoint* GetEntryPoint() const;

	/** True for P1 of the host (the first local player of the server machine): it appears in the house, not at the door. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	bool IsHostPlayerOne(const AController* Player) const;

	/**
	 * Starts the game on the welcome screen (Hub.Phase.Welcome): P1 gets no character and sees the AWB_HubWelcomeCamera until EndWelcome.
	 * Off by default. Never used back from a match (seamless travel), nor with WB.Hub.SkipWelcome 1.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|Welcome")
	bool bStartWithWelcome = false;

	/** True while the hub shows the welcome screen (Hub.Phase.Welcome). */
	UFUNCTION(BlueprintPure, Category = "Hub|Welcome")
	bool IsInWelcome() const;

	/** Server only. Ends the welcome screen (called by the welcome UI after the logo): Hub.Phase.Free, P1 appears in the house with the hub camera. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Hub|Welcome")
	void EndWelcome();

	/** Called (server) when the entry walk of Player is over, on arrival at the anchor: Player gets the control (Hub.Presence.Present). */
	void NotifyEntryWalkDone(AController* Player);

	virtual bool HandlePawnLeaving(AController* Exiting, APawn* LeavingPawn) override;

	/** A leaving player also leaves the hub station it used (AWB_HubStation_Base). */
	virtual void Logout(AController* Exiting) override;

protected:
	virtual void InitGameState() override;
	virtual void PostSeamlessTravel() override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;
	virtual void HandleSeamlessTravelPlayer(AController*& C) override;

private:
	/** True while a player brought by the seamless travel (back from a match) is set up: it appears in the house (D5). */
	bool bRestartingTravelledPlayer = false;

	/** Players held without a character during the welcome screen (P1 of the host); they appear at EndWelcome. */
	TArray<TWeakObjectPtr<APlayerController>> WelcomeHeldPlayers;

	/** Makes the AWB_HubWelcomeCamera the view of the held players (next frame, after their own camera set-up). */
	void ApplyWelcomeView();

	/** Gives Pawn the hub pass (DA_SessionRules HubPassProfile): any human as target, flat free pass, never a character switch. */
	void ApplyHubPassProfile(APawn* Pawn) const;

	/** Entry sequence of a player at the front door (server). */
	void StartEntry(AController* Player);
	void DoEntryDash(TWeakObjectPtr<AController> Player);
	void StartEntryWalk(TWeakObjectPtr<AController> Player);
	void FinishEntry(TWeakObjectPtr<AWB_PlayerState> PlayerState);
};

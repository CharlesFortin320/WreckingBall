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
 *   "Ding dong!" on every machine, then after EntryAnnounceDelay a forced Dash toward the arrival point; after EntryDashDuration, Hub.Presence.Present.
 * - A leaving player (local or network): Hub.Presence.Leaving, its character fades out over LeaveFadeDuration, then is destroyed. No bot.
 * Timings: DA_SessionRules_Default. The travel to a match is added by the lot 6.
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

	virtual bool HandlePawnLeaving(AController* Exiting, APawn* LeavingPawn) override;

protected:
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;

private:
	/** Entry sequence of a player at the front door (server). */
	void StartEntry(AController* Player);
	void DoEntryDash(TWeakObjectPtr<AController> Player);
	void FinishEntry(TWeakObjectPtr<AWB_PlayerState> PlayerState);
};

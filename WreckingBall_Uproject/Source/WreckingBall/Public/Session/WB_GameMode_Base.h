#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WB_GameMode_Base.generated.h"

class AWB_GameState_Base;

/**
 * Base GameMode of the hub and the match (devis fondations-hub, D1): parent of AWB_HubGameMode and BP_SoccerGamemode (so GM_Gym too).
 * Sets the project PlayerState (AWB_PlayerState) and GameState (AWB_GameState_Base), keeps the human cap of the session and the arrival lock,
 * and refuses a network client beyond them. The travel hub -> match -> hub is added by the lot 6.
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
};

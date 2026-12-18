#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "WB_GameState_Base.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnJoinLockChanged, bool, bLocked);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnTeamColorsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnAllPlayersLoaded);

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
};

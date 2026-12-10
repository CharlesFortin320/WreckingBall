#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "WB_GameState_Base.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnJoinLockChanged, bool, bLocked);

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

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_JoinLocked();

	/** True when no player may arrive any more. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_JoinLocked, Category = "Session")
	bool bJoinLocked = false;
};

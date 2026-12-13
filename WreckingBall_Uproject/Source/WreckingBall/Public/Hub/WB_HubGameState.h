#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Session/WB_GameState_Base.h"
#include "WB_HubGameState.generated.h"

class APlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnHubPhaseChanged, FGameplayTag, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnPlayerAnnounced, APlayerState*, ArrivingPlayer);

/**
 * Shared state of the hub (devis fondations-hub, section 3.2), replicated to every machine: the phase of the hub (Hub.Phase.*).
 * The chosen map and the teams of the launch are added by the Launch station (H8).
 * While it exists, the "new gamepad" requests of UWB_LocalPlayersSubsystem are on (on every machine of the hub).
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_HubGameState : public AWB_GameState_Base
{
	GENERATED_BODY()

public:
	AWB_HubGameState();

	/** Phase of the hub: Hub.Phase.Welcome (welcome screen at game start), Hub.Phase.Free, or Hub.Phase.Launching once a match was proposed. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	FGameplayTag GetHubPhase() const { return HubPhase; }

	/** Server only (the hub GameMode calls it). Sets the phase of the hub and fires OnHubPhaseChanged when it changes. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Hub")
	void SetHubPhase(FGameplayTag NewPhase);

	/** Called after the phase of the hub changed, on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Hub")
	FWB_OnHubPhaseChanged OnHubPhaseChanged;

	/** "Ding dong!": a player rings at the front door, on every machine (toast and sound in H5). Fired before the arrival Dash. */
	UPROPERTY(BlueprintAssignable, Category = "Hub")
	FWB_OnPlayerAnnounced OnPlayerAnnounced;

	/** Server only (the hub GameMode calls it): announces ArrivingPlayer on every machine (OnPlayerAnnounced). */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayerAnnounced(APlayerState* ArrivingPlayer);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_HubPhase();

	/** Phase of the hub (Hub.Phase.*). */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_HubPhase, Category = "Hub")
	FGameplayTag HubPhase;
};

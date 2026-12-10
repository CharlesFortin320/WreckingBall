#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Session/WB_GameState_Base.h"
#include "WB_HubGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnHubPhaseChanged, FGameplayTag, NewPhase);

/**
 * Shared state of the hub (devis fondations-hub, section 3.2), replicated to every machine: the phase of the hub (Hub.Phase.*).
 * The chosen map and the teams of the launch are added by the Launch station (H8).
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_HubGameState : public AWB_GameState_Base
{
	GENERATED_BODY()

public:
	AWB_HubGameState();

	/** Phase of the hub: Hub.Phase.Free, or Hub.Phase.Launching once a match was proposed. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	FGameplayTag GetHubPhase() const { return HubPhase; }

	/** Server only (the hub GameMode calls it). Sets the phase of the hub and fires OnHubPhaseChanged when it changes. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Hub")
	void SetHubPhase(FGameplayTag NewPhase);

	/** Called after the phase of the hub changed, on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Hub")
	FWB_OnHubPhaseChanged OnHubPhaseChanged;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_HubPhase();

	/** Phase of the hub (Hub.Phase.*). */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_HubPhase, Category = "Hub")
	FGameplayTag HubPhase;
};

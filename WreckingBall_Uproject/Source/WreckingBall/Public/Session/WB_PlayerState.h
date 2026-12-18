#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "GameplayTagContainer.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_PlayerState.generated.h"

class UWB_BallType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnTeamChanged, int32, NewTeamIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnLookChanged, const FWB_PlayerLook&, NewLook);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnChosenBallChanged, UWB_BallType*, NewBall);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnHubPresenceChanged, FGameplayTag, NewPresence);

/**
 * PlayerState of every player, human or bot, in the hub and in the match (devis fondations-hub, R1 and D6; formerly AWB_SoccerPlayerState).
 * Holds the choices of a player: team, look, starting ball, presence in the hub. Replicated, written only by the server (Set* functions),
 * kept across the seamless travel hub -> match -> hub (CopyProperties). Widgets and characters read it and react to its delegates,
 * which fire on the server and on every client.
 * The look is applied to the character the player controls (UWB_CharacterLookComponent), whenever the look or the pawn changes.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_PlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AWB_PlayerState();

	// ---- Team ----

	/** Team of the player: 0 or 1 (same values as UWB_TeamGoalComponent::DefendingTeamIndex; the colors come from the team definitions). -1: no team yet. Change it with SetTeam. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_TeamIndex, Category = "Team")
	int32 TeamIndex = -1;

	/** Called after the team changed (not when SetTeam receives the current team), on the server and the clients. NewTeamIndex: -1 when the team was removed. */
	UPROPERTY(BlueprintAssignable, Category = "Team")
	FWB_OnTeamChanged OnTeamChanged;

	/** Server only. Sets the team of the player (0, 1, -1 = no team) and fires OnTeamChanged when it changes. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Team")
	void SetTeam(int32 NewTeamIndex);

	/** Team of the player: 0, 1, or -1 = no team. */
	UFUNCTION(BlueprintPure, Category = "Team")
	int32 GetTeam() const { return TeamIndex; }

	/** True when the player has a team (TeamIndex 0 or more). */
	UFUNCTION(BlueprintPure, Category = "Team")
	bool HasTeam() const { return TeamIndex >= 0; }

	// ---- Local index ----

	/** Number of the player on his own machine (1 to 4: P1 to P4), for display only (R3). 0: not a local player of a machine (a bot). */
	UFUNCTION(BlueprintPure, Category = "Player")
	int32 GetLocalDisplayIndex() const { return LocalDisplayIndex; }

	/** Server only. Sets the number of the player on his machine (1 to 4; 0 = none). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Player")
	void SetLocalDisplayIndex(int32 NewIndex);

	// ---- Look ----

	/** Look of the player (D6), applied to the character he controls. */
	UFUNCTION(BlueprintPure, Category = "Look")
	const FWB_PlayerLook& GetLook() const { return Look; }

	/** Server only. Sets the look of the player and fires OnLookChanged when it changes; the controlled character applies it. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Look")
	void SetLook(const FWB_PlayerLook& NewLook);

	/** Called after the look changed, on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Look")
	FWB_OnLookChanged OnLookChanged;

	// ---- Ball ----

	/** Starting ball chosen by the player (Cosmetic station). None: no choice, the match uses its default ball. */
	UFUNCTION(BlueprintPure, Category = "Ball")
	UWB_BallType* GetChosenBall() const { return ChosenBall; }

	/** Server only. Sets the starting ball of the player and fires OnChosenBallChanged when it changes. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Ball")
	void SetChosenBall(UWB_BallType* NewBall);

	/** Called after the chosen ball changed, on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Ball")
	FWB_OnChosenBallChanged OnChosenBallChanged;

	// ---- Hub presence ----

	/** Where the player stands in the hub (Hub.Presence.Entering, Present, Recalled, Leaving). Empty outside the hub. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	FGameplayTag GetHubPresence() const { return HubPresence; }

	/** Server only. Sets the presence of the player in the hub and fires OnHubPresenceChanged when it changes. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Hub")
	void SetHubPresence(FGameplayTag NewPresence);

	/** Where the character appears at the end of its return to the center (capsule center), while the presence is Hub.Presence.Recalled. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	FVector GetHubRecallPoint() const { return HubRecallPoint; }

	/** Server only (UWB_HubRecallComponent). Sets the arrival point of the return to the center. */
	void SetHubRecallPoint(const FVector& NewPoint) { HubRecallPoint = NewPoint; }

	/** Called after the hub presence changed, on the server and the clients. */
	UPROPERTY(BlueprintAssignable, Category = "Hub")
	FWB_OnHubPresenceChanged OnHubPresenceChanged;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void CopyProperties(APlayerState* PlayerState) override;

	UFUNCTION()
	void OnRep_TeamIndex();

	UFUNCTION()
	void OnRep_Look();

	UFUNCTION()
	void OnRep_ChosenBall();

	UFUNCTION()
	void OnRep_HubPresence();

	/** The controlled pawn changed (native APlayerState::OnPawnSet): apply the look to the new character. */
	UFUNCTION()
	void HandlePawnSet(APlayerState* Player, APawn* NewPawn, APawn* OldPawn);

	/** Applies Look to the character of the player, when it has a UWB_CharacterLookComponent. */
	void ApplyLookToPawn() const;

	/** Hides the character, without collision, while it is sent back to the center, then shows it again. On every machine. */
	void ApplyRecallToPawn();

	/** Number of the player on his machine (1 to 4), 0 = none. */
	UPROPERTY(VisibleInstanceOnly, Replicated, Category = "Player")
	int32 LocalDisplayIndex = 0;

	/** Look of the player. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Look, Category = "Look")
	FWB_PlayerLook Look;

	/** Starting ball chosen by the player. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_ChosenBall, Category = "Ball")
	TObjectPtr<UWB_BallType> ChosenBall;

	/** Presence of the player in the hub. */
	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_HubPresence, Category = "Hub")
	FGameplayTag HubPresence;

	/** Arrival point of the return to the center. */
	UPROPERTY(VisibleInstanceOnly, Replicated, Category = "Hub")
	FVector HubRecallPoint = FVector::ZeroVector;

private:
	/** Character hidden by ApplyRecallToPawn. */
	TWeakObjectPtr<APawn> RecallHiddenPawn;
};

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "WB_HubStation_Base.generated.h"

class AWB_PlayerState;
class APlayerController;
class UBoxComponent;
class ULocalPlayer;
class UNetConnection;
class UWB_HubStationData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnStationUserChanged, AWB_PlayerState*, PlayerState);

/** One user of a hub station: its PlayerState and the anchor it occupies. Replicated in AWB_HubStation_Base::Users. */
USTRUCT(BlueprintType)
struct FWB_HubStationUser
{
	GENERATED_BODY()

	/** The player using the station. */
	UPROPERTY(BlueprintReadOnly, Category = "Station")
	TObjectPtr<AWB_PlayerState> PlayerState = nullptr;

	/** Index of the anchor it occupies (GetAnchors). */
	UPROPERTY(BlueprintReadOnly, Category = "Station")
	int32 AnchorIndex = INDEX_NONE;
};

/**
 * Skeleton of a hub station (devis fondations-hub, section 3.4, lot 7). Placed in the hub; settings in a UWB_HubStationData.
 * - InteractionZone: a player standing in it enters with the pass button (AWB_PlayerController::PressSwitchOrPass), the same button leaves (provisional).
 * - CharacterAnchors: each child component (arrows added in the Blueprint) is one anchor; without a child, the root itself is the only anchor.
 *   A child that has children is a set of anchors, used when that many players enter together (one set per player count: Anchors_1P, Anchors_2P...).
 * - Entry (server): refused above MaxUsersPerMachine for one machine, players of other machines accepted; bPullsAllLocalPlayers brings in every
 *   local player of the machine, placed in the order P1 to P4. A held ball is passed first, then the character is placed at its anchor and cannot move.
 * - On each machine, while one of its local players uses the station, its other local players are blocked (Input.Block.Station).
 * - Menu: opened and closed once per machine, whatever its number of users: Blueprint hooks OnLocalStationOpened / OnLocalStationClosed.
 * - Camera (bUsesStationCamera of the data): the view of the machine moves to the Camera component of the station, then back.
 * The walk to the anchor is out of this skeleton (H3). Other Blueprint hooks: OnLocalUserEntered / OnLocalUserLeft (one per player) / OnStationAction.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API AWB_HubStation_Base : public AActor
{
	GENERATED_BODY()

public:
	AWB_HubStation_Base();

	/** Settings of this station (DA_HubStation_<Name>). Required: without it, every entry is refused and a warning is logged. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	TObjectPtr<UWB_HubStationData> StationData;

	/** Fired on the server and on the machine of the player when a player enters the station. */
	UPROPERTY(BlueprintAssignable, Category = "Station")
	FWB_OnStationUserChanged OnStationEntered;

	/** Fired on the server and on the machine of the player when a player leaves the station. */
	UPROPERTY(BlueprintAssignable, Category = "Station")
	FWB_OnStationUserChanged OnStationLeft;

	// ---- Server ----

	/** Server: Requester (and every local player of its machine with bPullsAllLocalPlayers) enters the station. Returns true when the requester entered. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Station")
	bool TryEnter(APlayerController* Requester);

	/** Server: PlayerState leaves the station (with bPullsAllLocalPlayers, every user of its machine leaves with it). Returns true when it was a user. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Station")
	bool Leave(AWB_PlayerState* PlayerState);

	/** Server: action of a station without a menu (RequestStationAction). Fires OnStationAction when PlayerState is a user. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Station")
	bool HandleStationAction(AWB_PlayerState* PlayerState, FGameplayTag Action);

	/** Server: removes PlayerState alone from every station of the world (departure of a player): the other users stay, also with bPullsAllLocalPlayers. */
	static void RemoveFromAllStations(const UObject* WorldContext, AWB_PlayerState* PlayerState);

	// ---- Queries ----

	/** The station PlayerState uses, or None. Works on every machine (replicated users). */
	UFUNCTION(BlueprintPure, Category = "Station", meta = (WorldContext = "WorldContext"))
	static AWB_HubStation_Base* FindStationOf(const UObject* WorldContext, const APlayerState* PlayerState);

	/** The station whose interaction zone Pawn stands in (closest one), or None. */
	UFUNCTION(BlueprintPure, Category = "Station")
	static AWB_HubStation_Base* FindStationInReach(const APawn* Pawn);

	/** Current users and their anchors. */
	UFUNCTION(BlueprintPure, Category = "Station")
	const TArray<FWB_HubStationUser>& GetUsers() const { return Users; }

	/** True when PlayerState uses this station. */
	UFUNCTION(BlueprintPure, Category = "Station")
	bool IsUser(const APlayerState* PlayerState) const;

	/** Every anchor of the station, by name: children of CharacterAnchors (the children of a set instead of the set), or CharacterAnchors itself when it has none. */
	UFUNCTION(BlueprintPure, Category = "Station")
	TArray<USceneComponent*> GetAnchors() const;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** This machine starts to use the station: fired once, for its first local user, after MenuOpenDelay. Open the menu here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Station")
	void OnLocalStationOpened();

	/** The last local user of this machine left the station. Fired once, only after OnLocalStationOpened. Close the menu here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Station")
	void OnLocalStationClosed();

	/** A local player of this machine entered the station (one call per player; the menu goes in OnLocalStationOpened). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Station")
	void OnLocalUserEntered(AWB_PlayerState* PlayerState);

	/** A local player of this machine left the station. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Station")
	void OnLocalUserLeft(AWB_PlayerState* PlayerState);

	/** Server: a user of a station without a menu sent Action (RequestStationAction). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Station")
	void OnStationAction(AWB_PlayerState* PlayerState, FGameplayTag Action);

	/** Root of the station. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	/** A player standing in this volume can enter the station. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> InteractionZone;

	/** Parent of the anchors: add one child component (an arrow) per place, 1 to 4. The arrow gives the facing of the character. For places that depend on the number of players, add one Scene component per count (Anchors_1P to Anchors_4P) and put its arrows under it, P1 first by name. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> CharacterAnchors;

	/** Where the view goes while the station is used: attach a Camera component to it (bUsesStationCamera of the data). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> CameraAnchor;

private:
	UFUNCTION()
	void OnRep_Users();

	/** Server: one player enters at a free anchor (ball passed first, character placed and frozen). */
	bool AddUser(APlayerController* PlayerController, int32 AnchorIndex);

	/** Server: removes the user at Index and frees its character. */
	void RemoveUserAt(int32 Index);

	/** Local side: compares the users of this machine with the last known ones, fires the local events and sets the input blocks. */
	UFUNCTION()
	void RefreshLocalUsers();

	/** This machine got its first local user: camera move, then the opening of the menu after MenuOpenDelay. */
	void BeginLocalUse();

	/** This machine has no local user left: closes the menu and gives the view back. */
	void EndLocalUse();

	/** Fires OnLocalStationOpened. */
	void OpenLocalStation();

	/** Pops every input block this station pushed on this machine. */
	void ReleaseLocalBlocks();

	/** The anchors grouped by set (indices in GetAnchors). The direct arrows of CharacterAnchors make one set together. */
	TArray<TArray<int32>> GetAnchorSets() const;

	/** Server: places for PlayerCount players entering together: the smallest set with enough free anchors, else the set with the most. Clearance: an anchor closer than this to a user is not free. */
	TArray<int32> FindFreeAnchors(int32 PlayerCount, float Clearance) const;

	/** Server: the machine of a player (parent connection; null for the local players of the server). */
	static UNetConnection* GetMachine(const APlayerController* PlayerController);

	/** Users and their anchors (replicated). */
	UPROPERTY(ReplicatedUsing = OnRep_Users)
	TArray<FWB_HubStationUser> Users;

	/** Local players of this machine in the station, at the last refresh. */
	TArray<TWeakObjectPtr<AWB_PlayerState>> KnownLocalUsers;

	/** Local players of this machine this station blocked (Input.Block.Station). */
	TArray<TWeakObjectPtr<ULocalPlayer>> BlockedLocalPlayers;

	/** View of the machine before the station camera. */
	TWeakObjectPtr<AActor> PreviousViewTarget;

	/** Wait between the entry and the opening of the menu. */
	FTimerHandle OpenTimer;

	/** At least one local player of this machine uses the station. */
	bool bLocallyUsed = false;

	/** OnLocalStationOpened was fired and not yet closed. */
	bool bLocallyOpened = false;
};

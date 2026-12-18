#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "WB_LocalPlayersSubsystem.generated.h"

class APawn;
class AController;
class APlayerController;
class ULocalPlayer;
class FWB_LocalPlayersInputProcessor;
class UWB_LocalPlayerColumn_Base;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnUnassignedDevicePressed, FInputDeviceId, Device);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnLocalPlayersChanged);

/**
 * Local players of this machine (hub foundations, lot 2): gamepads <-> local players, P1-P4 index, input blocks.
 *
 * - P1 owns the keyboard and the first gamepad that presses a button (not the Windows order).
 * - A gamepad that belongs to no local player and presses A raises OnUnassignedDevicePressed, without creating anything;
 *   the answer is ConfirmNewLocalPlayer (new player) or AssignDeviceToPlayerOne (one more gamepad for P1). One request at a time.
 * - The P1-P4 index of a local player stays the same for the whole session; a freed place goes to the next arrival.
 * - A panel controlled by one local player (UWB_LocalPlayerColumn_Base) receives the keys of that player before CommonUI and the game.
 * - Input blocks are stacked by reason (Input.Block.* tags) and use the native APlayerController / APawn DisableInput.
 *   They belong to a map and are cleared by a new map, except Input.Block.Loading (the loading screen covers the travel).
 *
 * Settings: DA_SessionRules_Default (MaxLocalPlayersPerMachine, MaxHumansPerSession). Console: WB.LocalPlayers.*.
 */
UCLASS()
class WRECKINGBALL_API UWB_LocalPlayersSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Hard limit of local players on one machine (size of the P1-P4 table). The tuned limit is MaxLocalPlayersPerMachine. */
	static constexpr int32 MaxLocalSlots = 4;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Fires when a gamepad that belongs to no local player presses A, while join requests are enabled (hub). Answer with ConfirmNewLocalPlayer or AssignDeviceToPlayerOne. */
	UPROPERTY(BlueprintAssignable, Category = "LocalPlayers")
	FWB_OnUnassignedDevicePressed OnUnassignedDevicePressed;

	/** Fires when a local player arrives or leaves. */
	UPROPERTY(BlueprintAssignable, Category = "LocalPlayers")
	FWB_OnLocalPlayersChanged OnLocalPlayersChanged;

	/** Fires when the pending gamepad request ends: answered (new player or P1's gamepad), cancelled, or dropped (join requests off, new map). The "new gamepad" pop-up closes on it. */
	UPROPERTY(BlueprintAssignable, Category = "LocalPlayers")
	FWB_OnLocalPlayersChanged OnPendingDeviceCleared;

	// ---- Arrivals and departures ----

	/** Turns on the "new gamepad" requests. On in the hub only (set by AWB_HubGameState), off everywhere else so the match keeps its own flow. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers")
	void SetJoinRequestsEnabled(bool bEnabled);

	/** True while the "new gamepad" requests are on. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers")
	bool AreJoinRequestsEnabled() const { return bJoinRequestsEnabled; }

	/** True while a gamepad request waits for its answer. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers")
	bool HasPendingDevice() const { return PendingDevice.IsValid(); }

	/** Gamepad of the request that waits for its answer (invalid when none). */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers")
	FInputDeviceId GetPendingDevice() const { return PendingDevice; }

	/** Drops the pending gamepad request without answering it (P1 presses B on the pop-up). The gamepad may ask again. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers")
	void CancelPendingDevice();

	/** Creates a new local player driven by Device. Refused (false, reason in the log) when arrivals are locked, the machine already has its maximum of local players, or the session is full. Answers the pending request. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers")
	bool ConfirmNewLocalPlayer(FInputDeviceId Device);

	/** Gives Device to P1 (one more gamepad for P1). Refused when Device already drives another local player. Answers the pending request. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers")
	bool AssignDeviceToPlayerOne(FInputDeviceId Device);

	/** Creates a local player without a gamepad (debug, WB.LocalPlayers.Add). Same refusals as ConfirmNewLocalPlayer. Returns null when refused. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers")
	ULocalPlayer* AddLocalPlayerWithoutDevice();

	/** True when one more local player may arrive now. OutReason tells why not. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers")
	bool CanAddLocalPlayer(FString& OutReason) const;

	/** Removes LocalPlayer from the game (its pawn is destroyed). P1 cannot leave: P1 quits the game through the pause menu. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers")
	bool RequestLeave(ULocalPlayer* LocalPlayer);

	// ---- P1-P4 index ----

	/** P1-P4 number of LocalPlayer (1 to 4), 0 when unknown. Stable for the whole session. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers")
	int32 GetLocalDisplayIndex(const ULocalPlayer* LocalPlayer) const;

	/** Local player shown as P<DisplayIndex> (1 to 4), null when the place is free. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers")
	ULocalPlayer* GetLocalPlayerByDisplayIndex(int32 DisplayIndex) const;

	/** Number of local players on this machine. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers")
	int32 GetLocalPlayerCount() const;

	// ---- Input blocks ----

	/** Blocks the inputs of LocalPlayer for Reason (Input.Block.* tag). Several reasons can stack; inputs come back when the last one is removed. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers|Input", meta = (Categories = "Input.Block"))
	void PushInputBlock(ULocalPlayer* LocalPlayer, FGameplayTag Reason);

	/** Removes Reason from the input blocks of LocalPlayer. */
	UFUNCTION(BlueprintCallable, Category = "LocalPlayers|Input", meta = (Categories = "Input.Block"))
	void PopInputBlock(ULocalPlayer* LocalPlayer, FGameplayTag Reason);

	/** True when LocalPlayer has at least one input block. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers|Input")
	bool IsInputBlocked(const ULocalPlayer* LocalPlayer) const;

	/** Current input block reasons of LocalPlayer. */
	UFUNCTION(BlueprintPure, Category = "LocalPlayers|Input")
	FGameplayTagContainer GetInputBlocks(const ULocalPlayer* LocalPlayer) const;

	// ---- Panels controlled by one local player (UWB_LocalPlayerColumn_Base) ----

	/** Sends the keys of LocalPlayer to Column, until UnregisterColumn. Replaces its previous panel. */
	void RegisterColumn(ULocalPlayer* LocalPlayer, UWB_LocalPlayerColumn_Base* Column);

	/** True when LocalPlayer controls a panel (also while an input block or a request suspends it). */
	bool HasColumn(const ULocalPlayer* LocalPlayer) const;

	/** Stops sending keys to Column. */
	void UnregisterColumn(const UWB_LocalPlayerColumn_Base* Column);

	/** True when every registered panel is done. False when there is none. */
	bool AreAllColumnsDone() const;

	/** Panel that receives the keys of User now. None without a panel, or while the player has an input block, answers a gamepad request, the console is open, or the game window is not active. */
	UWB_LocalPlayerColumn_Base* GetColumnForUser(FPlatformUserId User) const;

	/** Writes the local players, their gamepads, P1-P4 index and input blocks to the log (WB.LocalPlayers.List). */
	void LogState() const;

	/** Called by the input processor for every key press of the machine. */
	void HandleKeyDown(const FKey& Key, FInputDeviceId Device, FPlatformUserId User, bool bRepeat);

private:
	void HandleLocalPlayerAdded(ULocalPlayer* LocalPlayer);
	void HandleLocalPlayerRemoved(ULocalPlayer* LocalPlayer);
	void HandlePostLoadMap(UWorld* World);

	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	/** Any pawn gets a controller (also the new PlayerController and pawn after a travel): a blocked local player stays blocked. */
	UFUNCTION()
	void HandlePawnControllerChanged(APawn* Pawn, AController* Controller);

	/** Gives the first gamepad press to P1 at start (P1 = keyboard + first gamepad that presses). True when the press was used. */
	bool TryClaimGamepadForPlayerOne(FInputDeviceId Device, FPlatformUserId User);

	ULocalPlayer* FindLocalPlayerForUser(FPlatformUserId User) const;
	int32 FindSlot(const ULocalPlayer* LocalPlayer) const;
	void ApplyInputBlock(ULocalPlayer* LocalPlayer) const;
	bool IsOwnViewportActive() const;

	/** Ends the pending gamepad request, if any, and fires OnPendingDeviceCleared. */
	void ClearPendingDevice();

	/** P1-P4 table: index 0 is P1. */
	TWeakObjectPtr<ULocalPlayer> Slots[MaxLocalSlots];

	/** Input block reasons per local player. */
	TMap<TWeakObjectPtr<ULocalPlayer>, FGameplayTagContainer> InputBlocks;

	/** Panel controlled by each local player, while one is open. */
	TMap<TWeakObjectPtr<ULocalPlayer>, TWeakObjectPtr<UWB_LocalPlayerColumn_Base>> Columns;

	TSharedPtr<FWB_LocalPlayersInputProcessor> InputProcessor;
	FDelegateHandle PostLoadMapHandle;
	FInputDeviceId PendingDevice;
	bool bJoinRequestsEnabled = false;
	bool bPlayerOneGamepadClaimed = false;
};

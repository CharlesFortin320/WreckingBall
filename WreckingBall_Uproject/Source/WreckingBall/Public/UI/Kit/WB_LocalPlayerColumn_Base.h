#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputCoreTypes.h"
#include "Types/SlateEnums.h"
#include "WB_LocalPlayerColumn_Base.generated.h"

class APawn;
class ULocalPlayer;
class UWB_LocalPlayerColumn_Base;
struct FAnalogInputEvent;
struct FKeyEvent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnColumnDoneChanged, UWB_LocalPlayerColumn_Base*, Column, bool, bDone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnColumnPauseRequested);

/**
 * Panel of a shared screen that only one local player controls (devis main-menu-hub, HM-15 / HM-20): cosmetic columns, later the launch panels.
 *
 * - BeginPlayerControl gives the panel to a local player: the gamepad of that player (and the keyboard for P1) drives this panel only.
 *   UWB_LocalPlayersSubsystem routes the keys before CommonUI, so they never reach the panel of another player, the menu of P1 nor the game.
 * - Back marks the panel done, Accept brings the player back. The screen closes when AreAllColumnsDone is true.
 * - Unplugging the last gamepad of the player, or its departure, marks the panel done: nobody waits for a missing player.
 * - The routing steps aside while the player has an input block (pause), answers a "new gamepad" request, or the console is open.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LocalPlayerColumn_Base : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fires when the panel becomes done (Back, gamepad unplugged, player gone) or active again (Accept). */
	UPROPERTY(BlueprintAssignable, Category = "Player Control")
	FWB_OnColumnDoneChanged OnDoneChanged;

	/** Fires when P1 presses a pause key: the screen opens the pause menu. The pause keys of the other players do nothing (HM-13). */
	UPROPERTY(BlueprintAssignable, Category = "Player Control")
	FWB_OnColumnPauseRequested OnPauseRequested;

	/** Keys that ask for the pause menu, for P1 only, also while its panel is done. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	TArray<FKey> PauseKeys;

	/** Keys that choose the focused element, or bring a done player back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	TArray<FKey> AcceptKeys;

	/** Keys that mark the panel done. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	TArray<FKey> BackKeys;

	/** Keys that show the previous tab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	TArray<FKey> PreviousTabKeys;

	/** Keys that show the next tab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	TArray<FKey> NextTabKeys;

	/** Back calls OnColumnBack instead of marking the panel done (launch screens: Back means No or not ready). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	bool bUseCustomBack = false;

	/** The character of the player ignores every input while the panel is controlled, keyboard and mouse included. For a screen used away from a station, which already freezes the character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	bool bHoldsCharacter = false;

	/** P1 can ask for the pause menu from this panel. Off: the pause keys do nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|Input")
	bool bAllowsPause = true;

	UWB_LocalPlayerColumn_Base(const FObjectInitializer& ObjectInitializer);

	/**
	 * Gives the panel to a local player. Its held keys are released first, so nothing stays pressed in the game.
	 * @param PlayerIndex Local player, 0 to 3 (P1 to P4).
	 * @return False, with a warning in the log, when there is no such local player.
	 */
	UFUNCTION(BlueprintCallable, Category = "Player Control")
	bool BeginPlayerControl(int32 PlayerIndex);

	/** Gives the inputs back to the game. Done by itself when the widget leaves the screen. */
	UFUNCTION(BlueprintCallable, Category = "Player Control")
	void EndPlayerControl();

	/** True while a local player controls the panel (also when it is done). */
	UFUNCTION(BlueprintPure, Category = "Player Control")
	bool HasPlayerControl() const { return ControllingPlayer.IsValid(); }

	/** Local player that controls the panel, or None. */
	UFUNCTION(BlueprintPure, Category = "Player Control")
	ULocalPlayer* GetControllingPlayer() const { return ControllingPlayer.Get(); }

	/** Marks the panel done or active again. Nothing happens when it already is. */
	UFUNCTION(BlueprintCallable, Category = "Player Control")
	void SetDone(bool bNewDone);

	/** True when the player is done with the panel. */
	UFUNCTION(BlueprintPure, Category = "Player Control")
	bool IsDone() const { return bIsDone; }

	/** True when every controlled panel of this machine is done. False when there is none. Check it on OnDoneChanged to close the screen. */
	UFUNCTION(BlueprintPure, Category = "Player Control", meta = (WorldContext = "WorldContext"))
	static bool AreAllColumnsDone(const UObject* WorldContext);

	/** Key press of the controlling player, from the input processor. True = consumed. */
	bool HandlePlayerKeyDown(const FKeyEvent& KeyEvent);

	/** Key release of the controlling player. True = consumed. */
	bool HandlePlayerKeyUp(const FKeyEvent& KeyEvent);

	/** Stick or trigger of the controlling player. True = consumed. */
	bool HandlePlayerAnalog(const FAnalogInputEvent& AnalogEvent);

protected:
	virtual void NativeDestruct() override;

	/** The player moves the focus (D-pad, left stick, arrow keys). Not called while the panel is done. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player Control")
	void OnColumnNavigate(EUINavigation Direction);

	/** The player changes tab: Step is -1 (previous) or 1 (next). Not called while the panel is done. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player Control")
	void OnColumnTab(int32 Step);

	/** The player chooses the focused element. Not called while the panel is done. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player Control")
	void OnColumnAccept();

	/** The player presses Back, only with Use Custom Back. Not called while the panel is done. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player Control")
	void OnColumnBack();

	/** The panel became done or active again: update its look. Called before OnDoneChanged. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Player Control")
	void OnColumnDoneChanged(bool bDone);

private:
	UFUNCTION()
	void HandleLocalPlayersChanged();

	void HandleDeviceConnectionChanged(EInputDeviceConnectionState NewState, FPlatformUserId User, FInputDeviceId Device);

	/** Stops or gives back the inputs of the character of the player (bHoldsCharacter). */
	void SetCharacterHeld(bool bHeld);

	/** True for a key this panel uses. */
	bool IsColumnKey(const FKeyEvent& KeyEvent) const;

	TWeakObjectPtr<ULocalPlayer> ControllingPlayer;
	FDelegateHandle DeviceConnectionHandle;
	bool bIsDone = false;

	/** Character whose inputs this panel stopped. */
	TWeakObjectPtr<APawn> HeldCharacter;
};

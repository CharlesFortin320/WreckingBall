#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WB_ToastHost.generated.h"

class UImage;
class UPanelWidget;
class UTextBlock;
class UWB_MotionPlayer;

/**
 * One toast of the hub (WBP_Toast, devis main-menu-hub section 4.1): a short message in the color of a player, never interactive.
 * Name the widgets MessageText and ColorChip in the child Blueprint and the host fills them; OnToastSetup can add the rest.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_Toast : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fills the toast: MessageText gets Message, ColorChip gets Color, then OnToastSetup runs. Called by UWB_ToastHost. */
	void SetupToast(const FText& Message, FLinearColor Color);

	/** Called after the host has filled MessageText and ColorChip, for any extra look (icon, outline color). */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI|Toast")
	void OnToastSetup(const FText& Message, FLinearColor Color);

protected:
	/** Text of the message (optional: name a text block MessageText). */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Toast", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MessageText;

	/** Chip tinted with the color of the player (optional: name an image ColorChip). */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Toast", meta = (BindWidgetOptional))
	TObjectPtr<UImage> ColorChip;
};

/** One toast shown by UWB_ToastHost, with its age in real seconds. */
USTRUCT()
struct FWB_ActiveToast
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UWB_Toast> Widget = nullptr;

	/** Real seconds since the toast appeared. */
	float Age = 0.f;

	/** True once its exit has started. */
	bool bLeaving = false;
};

/** One toast waiting for a free place. */
USTRUCT()
struct FWB_PendingToast
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	FText Message;

	UPROPERTY(Transient)
	FLinearColor Color = FLinearColor::White;
};

/**
 * Stack of toasts at the top-center of the screen (WBP_ToastHost, devis main-menu-hub section 4.1): at most ToastMaxVisible at once,
 * the next ones wait; each one drops in, stays ToastLifetime seconds, then rises and fades out (timings in DA_UIMotion_Hub).
 * Runs on real time, also while the game is paused. Needs a panel named ToastList (a Vertical Box) and ToastClass (WBP_Toast).
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_ToastHost : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Shows a toast, or queues it when ToastMaxVisible toasts are already on screen.
	 * @param Message Text of the toast (from a String Table).
	 * @param Color Color of the player the toast is about (DA_PlayerColors), or a UI palette color.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Toast")
	void PushToast(const FText& Message, FLinearColor Color);

	/** Removes every toast at once, shown or waiting (e.g. when the screen closes). */
	UFUNCTION(BlueprintCallable, Category = "UI|Toast")
	void ClearToasts();

	/** Number of toasts on screen, leaving ones included. */
	UFUNCTION(BlueprintPure, Category = "UI|Toast")
	int32 GetVisibleToastCount() const { return Active.Num(); }

protected:
	/** Toast widget created for each message (WBP_Toast). Empty: PushToast logs a warning and shows nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Toast")
	TSubclassOf<UWB_Toast> ToastClass;

	/** Panel that stacks the toasts, newest at the bottom (name a Vertical Box ToastList). */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Toast", meta = (BindWidget))
	TObjectPtr<UPanelWidget> ToastList;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Creates the toast widget, adds it to ToastList and plays its drop. */
	void ShowToast(const FText& Message, FLinearColor Color);

	UPROPERTY(Transient)
	TArray<FWB_ActiveToast> Active;

	UPROPERTY(Transient)
	TArray<FWB_PendingToast> Pending;
};

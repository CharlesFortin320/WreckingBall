#pragma once

#include "CoreMinimal.h"
#include "UI/Loading/WB_LoadingScreenTypes.h"
#include "UI/Loading/WB_LoadingWidget_Base.h"
#include "WB_LoadingPlayerCard_Base.generated.h"

class UBorder;
class UImage;
class UProgressBar;
class UTextBlock;
class UWidget;

/**
 * Player card of the loading screen (WBP_LoadingPlayerCard, devis loading-screen section 2.1): avatar with its label (P1, initial, COM),
 * name cut with an ellipsis, and the load state on the right (Ready, percentage, Connecting, Dropped).
 * Every named widget is optional: the child Blueprint only lays them out. States, colors and texts come from DA_LoadingScreen_Default
 * and from the text properties below (ST_UI_Loading).
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LoadingPlayerCard_Base : public UWB_LoadingWidget_Base
{
	GENERATED_BODY()

public:
	/**
	 * Shows Entry on the card. The card pops (DA ReadyPopScale, ReadyPopDuration) when the same player becomes Ready.
	 * @param Entry Player to show (from the loading roster).
	 */
	UFUNCTION(BlueprintCallable, Category = "Loading|Card")
	void SetEntry(const FWB_LoadingPlayerEntry& Entry);

	/** Player shown on the card (PlayerId -1 before the first SetEntry). */
	UFUNCTION(BlueprintPure, Category = "Loading|Card")
	const FWB_LoadingPlayerEntry& GetEntry() const { return CurrentEntry; }

protected:
	/** Text of the Ready state (ST_UI_Loading, Loading.State.Ready). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Card")
	FText ReadyText;

	/** Text of the Connecting state (ST_UI_Loading, Loading.State.Connecting). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Card")
	FText ConnectingText;

	/** Text of the Dropped state: the player left during the load (ST_UI_Loading, Loading.State.Dropped). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Card")
	FText DroppedText;

	/** Widest name, in Slate units; a longer name is cut with an ellipsis (rule HM-03). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Card", meta = (ClampMin = "0"))
	float NameMaxWidth = 195.f;

	/** Widget that pops when the card becomes Ready (name it CardBody; pivot 0.5, 0.5). The card itself slides in from its side. */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CardBody;

	/** Round avatar filled with the player color (name it Avatar). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Avatar;

	/** Label inside the avatar: P1 to P4, initial or COM (name it AvatarLabel). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AvatarLabel;

	/** Player name (name it NameText). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	/** State under the name: Ready, Connecting, Dropped (name it StateText). Hidden while loading with a percentage. */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StateText;

	/** Small load bar under the name, shown while loading with a known percentage (name it LoadBar). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> LoadBar;

	/** Load percentage on the right, e.g. 64 % (name it PercentText). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PercentText;

	/** Green check badge on the right, shown when Ready (name it ReadyBadge). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ReadyBadge;

	/** Small spinner on the right, shown while connecting or loading without a percentage (name it StateSpinner, MI_UI_Spinner). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Card", meta = (BindWidgetOptional))
	TObjectPtr<UImage> StateSpinner;

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Name color set on NameText in the Blueprint, given back when a bot card shows a human again. */
	FSlateColor HumanNameColor;

	/** Shows the state part of the card (right side and the line under the name). */
	void ApplyState(const FWB_LoadingPlayerEntry& Entry);

	/** Pops CardBody (Ready). */
	void PlayReadyPopAnim();

	FWB_LoadingPlayerEntry CurrentEntry;
};

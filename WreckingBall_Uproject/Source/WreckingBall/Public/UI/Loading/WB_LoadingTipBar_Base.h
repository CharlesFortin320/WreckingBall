#pragma once

#include "CoreMinimal.h"
#include "UI/Loading/WB_LoadingWidget_Base.h"
#include "WB_LoadingTipBar_Base.generated.h"

class UImage;
class UTextBlock;

/**
 * Bottom band of the loading screen (WBP_LoadingTipBar, devis loading-screen section 2): a tip on the left, a spinner and
 * "Loading the field..." on the right. Tips come from DA_LoadingScreen_Default (Tips), drawn at random without the same one twice
 * in a row; one changes every TipDuration seconds with a fade of TipFadeDuration (real time).
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LoadingTipBar_Base : public UWB_LoadingWidget_Base
{
	GENERATED_BODY()

public:
	/** Shows a new tip at random and starts changing tips every TipDuration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Tips")
	void StartTips();

protected:
	/** Text of the tip (name it TipText). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Tips", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TipText;

	/** Spinner next to "Loading the field..." (name it Spinner, MI_UI_Spinner). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Tips", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Spinner;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Writes a tip drawn at random, never the one shown now (when there are two or more). */
	void ShowNextTip();

	int32 TipIndex = INDEX_NONE;

	/** Real time when the current tip appeared; negative when the tips are stopped. */
	double TipStartTime = -1.0;
};

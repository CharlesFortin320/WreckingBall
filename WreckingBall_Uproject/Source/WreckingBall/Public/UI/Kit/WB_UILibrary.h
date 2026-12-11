#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styling/SlateBrush.h"
#include "WB_UILibrary.generated.h"

class UWB_UIPalette;

/**
 * Small reusable logic of the game UI kit (devis main-menu-hub): palette lookups for the widgets and name truncation (HM-03).
 * Widgets read colors here or through their Config variables, never as literal values.
 */
UCLASS()
class WRECKINGBALL_API UWB_UILibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** UI palette set in Project Settings > Game > Wrecking Ball UI. None, with a warning in the log, when the setting is empty. */
	UFUNCTION(BlueprintPure, Category = "UI|Palette")
	static const UWB_UIPalette* GetUIPalette();

	/**
	 * Interface color of Tag (UI.Color.*) from the UI palette. Returns false, with magenta in OutColor and a warning in the log,
	 * when the palette or the color is missing.
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Palette", meta = (ReturnDisplayName = "Found"))
	static bool GetUIColor(FGameplayTag Tag, FLinearColor& OutColor);

	/**
	 * Brush of the surface Tag (UI.Surface.*) from the UI palette, e.g. the preset of WBP_BaseBorder. Returns false, with an empty brush
	 * and a warning in the log, when the palette or the surface is missing.
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Palette", meta = (ReturnDisplayName = "Found"))
	static bool GetUISurfaceBrush(FGameplayTag Tag, FSlateBrush& OutBrush);

	/**
	 * Fits a player name in a fixed width (HM-03): cuts the name and adds an ellipsis until Name + Suffix fit in MaxWidth.
	 * The suffix (e.g. " (2)") is never cut. Returns Name + Suffix unchanged when it fits, or when Slate cannot measure text (server).
	 * @param Name Player name (Steam name online, P1-P4 locally).
	 * @param Suffix Text kept whole after the name, e.g. " (2)" for a second local player of the same account. Can be empty.
	 * @param Font Font of the text block that shows the name.
	 * @param MaxWidth Width available in Slate units (the width of the text block at 1080p).
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Text")
	static FText TruncateDisplayName(const FText& Name, const FText& Suffix, const FSlateFontInfo& Font, float MaxWidth);
};

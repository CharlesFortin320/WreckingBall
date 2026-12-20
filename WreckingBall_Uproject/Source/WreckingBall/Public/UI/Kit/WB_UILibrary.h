#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styling/SlateBrush.h"
#include "WB_UILibrary.generated.h"

class UBorder;
class UCommonActivatableWidget;
class UCommonActivatableWidgetContainerBase;
class UCommonTextStyle;
class UTextBlock;
class UWidget;
class UWB_DerbyLayout;
class UWB_MotionSet;
class UWB_UIPalette;
class UWB_UIMotion;

/** Called when a CommonUI stack or queue shows another screen. DisplayedWidget is None when the container becomes empty. */
DECLARE_DYNAMIC_DELEGATE_OneParam(FWB_OnDisplayedWidgetChanged, UCommonActivatableWidget*, DisplayedWidget);

/**
 * Look options of WBP_BaseText (devis main-menu-hub, lot B): an optional CommonUI text style and one-off outline / shadow overrides.
 * All empty or off by default: the text keeps its FontInfo and Color, as before the lot.
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_TextStyleOptions
{
	GENERATED_BODY()

	/** CommonUI text style (TS_*). When set, its font, color and drop shadow replace FontInfo and Color. Empty = FontInfo and Color as before. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style")
	TSubclassOf<UCommonTextStyle> TextStyle;

	/** Turns on the outline override below (one-off case; the TS_* styles already carry their outline). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (InlineEditConditionToggle))
	bool bOverrideOutline = false;

	/** Outline size in Slate units, drawn around the letters. 0 = no outline. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (EditCondition = "bOverrideOutline", ClampMin = "0"))
	int32 OutlineSize = 2;

	/** Outline color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (EditCondition = "bOverrideOutline"))
	FLinearColor OutlineColor = FLinearColor::Black;

	/** Turns on the drop shadow override below (one-off case; the TS_* styles already carry their shadow). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (InlineEditConditionToggle))
	bool bOverrideShadow = false;

	/** Solid drop shadow offset in Slate units (Y down). (0, 0) = no shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (EditCondition = "bOverrideShadow"))
	FVector2D ShadowOffset = FVector2D(0.0, 4.0);

	/** Drop shadow color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (EditCondition = "bOverrideShadow"))
	FLinearColor ShadowColor = FLinearColor::Black;
};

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

	/** UI timings (DA_UIMotion_Hub) set in Project Settings > Game > Wrecking Ball UI. None, with a warning in the log, when the setting is empty. */
	UFUNCTION(BlueprintPure, Category = "UI|Motion")
	static const UWB_UIMotion* GetUIMotion();

	/** Measures of the Derby scoreboard (DA_DerbyLayout_Default) set in Project Settings > Game > Wrecking Ball UI. None, with a warning in the log, when the setting is empty. */
	UFUNCTION(BlueprintPure, Category = "UI|Match")
	static const UWB_DerbyLayout* GetDerbyLayout();

	/** Motion sequences of the match (DA_MotionSet_Default) set in Project Settings > Game > Wrecking Ball UI. None, with a warning in the log, when the setting is empty. */
	UFUNCTION(BlueprintPure, Category = "UI|Match")
	static const UWB_MotionSet* GetMotionSet();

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
	 * Recolors the outline of a Border whose brush is a Rounded Box (e.g. the equipped outline of WBP_CosmeticItem), keeping the radius and
	 * width set in the Designer. SetBrushColor tints only the fill of the brush, never its outline.
	 * @param Target Border to recolor. Nothing happens when it is None.
	 * @param OutlineColor New outline color, drawn with its own opacity even when the fill is transparent.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Palette")
	static void SetBorderOutlineColor(UBorder* Target, FLinearColor OutlineColor);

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

	/**
	 * Two capital letters that stand for a player name on a badge without a portrait: first character of the first two words ("COM 3" gives "C3",
	 * "Lou_Kicks" gives "LK"), or the first two characters of a single word ("Hugo" gives "HU"). Spaces, '_', '-' and '.' separate the words.
	 * Empty when the name is empty.
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Text", meta = (ReturnDisplayName = "Initials"))
	static FText GetNameInitials(const FText& Name);

	/**
	 * Applies the look of a text block (WBP_BaseText.SyncTextAndFont): the text style of Options when it is set, otherwise FallbackFont and
	 * FallbackColor, then the outline and shadow overrides of Options. Without a style or an override, the shadow is turned off.
	 * @param Target Text block to restyle. Nothing happens when it is None.
	 * @param Options Text style and overrides (WBP_BaseText Config variable).
	 * @param FallbackFont Font used when Options has no text style (WBP_BaseText FontInfo).
	 * @param FallbackColor Color used when Options has no text style (WBP_BaseText Color).
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Text")
	static void ApplyTextStyle(UTextBlock* Target, const FWB_TextStyleOptions& Options, const FSlateFontInfo& FallbackFont, FLinearColor FallbackColor);

	/** Font of the text style Options would apply (style font, or FallbackFont, plus the outline override). Use it to measure text, e.g. TruncateDisplayName. */
	UFUNCTION(BlueprintPure, Category = "UI|Text")
	static FSlateFontInfo GetTextStyleFont(const FWB_TextStyleOptions& Options, const FSlateFontInfo& FallbackFont);

	/**
	 * Rectangle of Widget in the local space of Panel (one of its ancestors), from the geometry of the last frame, e.g. to move the
	 * underline of WBP_TabBar under the active tab. Returns false, with zeros, when either widget has not been drawn yet.
	 * @param Widget Widget to locate (e.g. the active tab button).
	 * @param Panel Ancestor whose local space receives the result (e.g. the overlay that holds the underline).
	 * @param OutPosition Top-left corner of Widget in Panel, in Slate units.
	 * @param OutSize Size of Widget in Panel units.
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Layout", meta = (ReturnDisplayName = "Found"))
	static bool GetWidgetRectInPanel(const UWidget* Widget, const UWidget* Panel, FVector2D& OutPosition, FVector2D& OutSize);

	/**
	 * Calls Event each time Container shows another screen (CommonUI OnDisplayedWidgetChanged, not exposed to Blueprint), e.g. so
	 * WBP_Layer can fade its single veil. Event receives None when the container becomes empty. A new call from the same object
	 * replaces its previous binding on this container.
	 * @param Container CommonUI stack or queue to watch (e.g. the ScreenStack of WBP_Layer). Nothing happens when it is None.
	 * @param Event Event to call, bound to a Blueprint custom event.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Layer")
	static void BindToDisplayedWidgetChanged(UCommonActivatableWidgetContainerBase* Container, FWB_OnDisplayedWidgetChanged Event);
};

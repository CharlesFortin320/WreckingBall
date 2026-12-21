#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "Fonts/SlateFontInfo.h"
#include "GameplayTagContainer.h"
#include "Styling/SlateBrush.h"
#include "WB_UIPalette.generated.h"

class UCommonButtonStyle;
class UCommonTextStyle;
class UWB_DerbyLayout;
class UWB_MotionSet;
class UWB_UIMotion;
class UWB_LoadingScreenData;
class UWB_PortraitStudioProfile;

/**
 * One surface of the UI kit (card, menu item, chip, key badge...): the brush drawn by the widgets and the values pushed into its material instance.
 * WB Tools > Content > UI Palette writes FillColor, OutlineColor, ShadowColor (vector) and Radius, OutlineWidth, ShadowOffsetY (scalar) into the
 * material instance of Brush, when it has those parameters (MF_UI_ToyBox, devis main-menu-hub lot M).
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_UISurface
{
	GENERATED_BODY()

	/** Brush drawn by the widgets (WBP_BaseBorder preset, CommonUI button styles). Its resource is a material instance of M_UI_Master. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface")
	FSlateBrush Brush;

	/** Fill color (UI.Color.* of the palette). Empty: the material instance keeps its value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (Categories = "UI.Color"))
	FGameplayTag FillColor;

	/** Outline color (UI.Color.* of the palette). Empty: the material instance keeps its value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (Categories = "UI.Color"))
	FGameplayTag OutlineColor;

	/** Color of the solid drop shadow (UI.Color.* of the palette). Empty: the material instance keeps its value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (Categories = "UI.Color"))
	FGameplayTag ShadowColor;

	/** Corner radius in pixels at 1080p (9, 12, 14, 18 or 24 in the mockups). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0"))
	float Radius = 18.f;

	/** Outline width in pixels at 1080p (2 chips and keys, 3 cases, 4 cards and items). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0"))
	float OutlineWidth = 4.f;

	/** Downward offset of the solid drop shadow in pixels at 1080p (3, 4, 5 or 8), without blur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0"))
	float ShadowOffsetY = 5.f;
};

/** Values written into one CommonUI text style (TS_*) by WB Tools > Content > UI Palette. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_UITextStyleSpec
{
	GENERATED_BODY()

	/** Text style that receives the values (a Blueprint child of CommonTextStyle, e.g. TS_Title). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style")
	TSoftClassPtr<UCommonTextStyle> Style;

	/** Composite font (Font_UI_Display or Font_UI_Body). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (AllowedClasses = "/Script/Engine.Font"))
	TObjectPtr<const UObject> Font = nullptr;

	/** Typeface of the font: Regular, SemiBold or ExtraBold. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style")
	FName Typeface = TEXT("Regular");

	/** Font size at 1080p. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (ClampMin = "1"))
	int32 Size = 18;

	/** Text color (UI.Color.* of the palette). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (Categories = "UI.Color"))
	FGameplayTag Color;

	/** Outline of the font in pixels (0: none; 2 usual, 3 home screen, 5 logo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (ClampMin = "0"))
	int32 OutlineSize = 0;

	/** Outline color (UI.Color.* of the palette). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (Categories = "UI.Color"))
	FGameplayTag OutlineColor;

	/** Solid drop shadow offset in pixels (zero: no shadow; Y 4 usual, 6 home screen, 14 logo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style")
	FVector2D ShadowOffset = FVector2D::ZeroVector;

	/** Shadow color (UI.Color.* of the palette). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text Style", meta = (Categories = "UI.Color"))
	FGameplayTag ShadowColor;
};

/**
 * Values written into one CommonUI button style (BS_Toy_*) by WB Tools > Content > UI Palette. Each state is a surface of the palette (UI.Surface.*);
 * an empty tag leaves that state of the style unchanged.
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_UIButtonStyleSpec
{
	GENERATED_BODY()

	/** Button style that receives the values (a Blueprint child of CommonButtonStyle, e.g. BS_Toy_Primary). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style")
	TSoftClassPtr<UCommonButtonStyle> Style;

	/** Surface of the normal state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style", meta = (Categories = "UI.Surface"))
	FGameplayTag Normal;

	/** Surface of the hovered and focused state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style", meta = (Categories = "UI.Surface"))
	FGameplayTag Focused;

	/** Surface of the pressed state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style", meta = (Categories = "UI.Surface"))
	FGameplayTag Pressed;

	/** Surface of the disabled state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style", meta = (Categories = "UI.Surface"))
	FGameplayTag Disabled;

	/** Surface of the selected state (active tab). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style", meta = (Categories = "UI.Surface"))
	FGameplayTag Selected;

	/** Text style of the normal state. Empty: unchanged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style")
	TSoftClassPtr<UCommonTextStyle> TextStyle;

	/** Text style of the hovered and focused state. Empty: unchanged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style")
	TSoftClassPtr<UCommonTextStyle> FocusedTextStyle;

	/** Text style of the selected state. Empty: unchanged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style")
	TSoftClassPtr<UCommonTextStyle> SelectedTextStyle;

	/** Text style of the disabled state. Empty: unchanged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button Style")
	TSoftClassPtr<UCommonTextStyle> DisabledTextStyle;
};

/**
 * Palette of the game UI (DA_UIPalette, devis main-menu-hub, lot S): the only place of the interface colors (ink, cream, highlight,
 * accept / refuse / info / warn), of the kit surfaces and of the values of the CommonUI styles.
 * Slot colors stay in DA_PlayerColors and team colors in DA_TeamDefinitions. Tools colors stay in DA_ToolsStyle_Default.
 * Change a value, then run WB Tools > Content > UI Palette: the text styles, button styles and material instances follow.
 * The game reads the asset set in Project Settings > Game > Wrecking Ball UI, through UWB_UILibrary.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.UI"))
class WRECKINGBALL_API UWB_UIPalette : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Interface colors by token (UI.Color.Ink, UI.Color.Cream, UI.Color.Highlight...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Colors", meta = (Categories = "UI.Color", ForceInlineRow))
	TMap<FGameplayTag, FLinearColor> Colors;

	/** Surfaces of the kit by token (UI.Surface.Card, UI.Surface.MenuItem...): brush, colors and shape of each one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surfaces", meta = (Categories = "UI.Surface", ForceInlineRow))
	TMap<FGameplayTag, FWB_UISurface> Surfaces;

	/** Values of the CommonUI text styles (TS_*), written by WB Tools > Content > UI Palette. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Styles")
	TArray<FWB_UITextStyleSpec> TextStyles;

	/** Values of the CommonUI button styles (BS_Toy_*), written by WB Tools > Content > UI Palette. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Styles")
	TArray<FWB_UIButtonStyleSpec> ButtonStyles;

	/** Color of Tag. Returns false, and magenta in OutColor, when the palette has no such color. */
	UFUNCTION(BlueprintPure, Category = "UI|Palette", meta = (ReturnDisplayName = "Found"))
	bool FindColor(FGameplayTag Tag, FLinearColor& OutColor) const;

	/** Surface of Tag. Returns false, and an empty surface in OutSurface, when the palette has no such surface. */
	UFUNCTION(BlueprintPure, Category = "UI|Palette", meta = (ReturnDisplayName = "Found"))
	bool FindSurface(FGameplayTag Tag, FWB_UISurface& OutSurface) const;
};

/** Project setting that points to the UI palette used by the game and by WB Tools > Content > UI Palette. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Wrecking Ball UI"))
class WRECKINGBALL_API UWB_UIDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** UI palette (DA_UIPalette) read by UWB_UILibrary and the UI Palette tool. Empty: palette colors are not applied and a warning is logged. */
	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftObjectPtr<UWB_UIPalette> UIPalette;

	/** UI timings (DA_UIMotion_Hub) read by UWB_UILibrary::GetUIMotion: durations, easings and distances of the hub UI kit animations. */
	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftObjectPtr<UWB_UIMotion> UIMotion;

	/** Loading screen settings (DA_LoadingScreen_Default) read by UWB_LoadingScreenData::GetLoadingScreenData. Empty: no loading screen, with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "UI")
	TSoftObjectPtr<UWB_LoadingScreenData> LoadingScreen;

	/** Measures and states of the Derby scoreboard (DA_DerbyLayout_Default) read by UWB_UILibrary::GetDerbyLayout. */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Match")
	TSoftObjectPtr<UWB_DerbyLayout> DerbyLayout;

	/** Motion sequences of the match (DA_MotionSet_Default) read by UWB_UILibrary::GetMotionSet: countdown, OUT!, SCORE!, goal transitions. */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Match")
	TSoftObjectPtr<UWB_MotionSet> MotionSet;

	/** Player portraits (DA_PortraitStudio_Default) read by UWB_PortraitSubsystem: studio, pose, image size. Empty: no portrait (badges instead), with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Portrait")
	TSoftObjectPtr<UWB_PortraitStudioProfile> PortraitStudio;

	/** Most generated images kept in memory by UWB_ImageCacheSubsystem (portraits...); the least recently used go first. */
	UPROPERTY(Config, EditAnywhere, Category = "UI|Portrait", meta = (ClampMin = "1"))
	int32 ImageCacheMaxImages = 64;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "WB_ToolsStyleProfile.generated.h"

/**
 * Look of one level of header in the WB Tools panels (not the AI Inspector): section titles (LEVELS, DEBUG KEYS...) and group headers of
 * the lists (OFFICIAL LEVELS (6), a command category...). Sizes in pixels of the mockup at 100 %.
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_ToolsHeaderStyle
{
	GENERATED_BODY()

	/** Text size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header", meta = (ClampMin = "6"))
	float Size = 13.f;

	/** Typeface of the font: Regular, Medium, SemiBold or Bold (Inter); Regular or Medium with the mono font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	FName Typeface = TEXT("Bold");

	/** Use the mono font (JetBrains Mono) instead of the text font (Inter). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	bool bMono = false;

	/** Color of the text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	FLinearColor TextColor = FLinearColor::White;

	/** Color of the count after the title of a group header, e.g. the (6) of OFFICIAL LEVELS (6). Not used by the section titles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	FLinearColor CountColor = FLinearColor::Gray;

	/** Color of the accent stripe at the left of the header. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	FLinearColor AccentColor = FLinearColor::Transparent;

	/** Width of the accent stripe (0: no stripe). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header", meta = (ClampMin = "0"))
	float AccentWidth = 0.f;

	/** Background band behind the whole header row (alpha 0: no band). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	FLinearColor BandColor = FLinearColor::Transparent;

	/** Write the title in capitals. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	bool bUpperCase = true;

	/** Extra space between the letters, in thousandths of the font size (0: normal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header")
	int32 LetterSpacing = 0;

	/** Space above the header, to separate it from what comes before. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header", meta = (ClampMin = "0"))
	float MarginTop = 8.f;

	/** Space under the header. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header", meta = (ClampMin = "0"))
	float MarginBottom = 4.f;

	/** Vertical padding inside the band (around the text). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header", meta = (ClampMin = "0"))
	float PaddingV = 4.f;

	/** Space between the accent stripe (or the left edge) and the text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Header", meta = (ClampMin = "0"))
	float PaddingH = 8.f;

	/** Class defaults of the section titles: large, bold, primary text, violet accent stripe. */
	static FWB_ToolsHeaderStyle MakeSectionTitleDefaults()
	{
		FWB_ToolsHeaderStyle Style;
		Style.Size = 16.f;
		Style.Typeface = TEXT("Bold");
		Style.TextColor = FLinearColor(FColor(0xE6, 0xE8, 0xEB));
		Style.CountColor = FLinearColor(FColor(0x9A, 0xA1, 0xAB));
		Style.AccentColor = FLinearColor(FColor(0xA7, 0x8B, 0xFA));
		Style.AccentWidth = 3.f;
		Style.LetterSpacing = 60;
		Style.MarginTop = 12.f;
		Style.MarginBottom = 4.f;
		Style.PaddingV = 2.f;
		Style.PaddingH = 8.f;
		return Style;
	}

	/** Class defaults of the group headers of the lists: bold violet text on a raised band, count in grey. */
	static FWB_ToolsHeaderStyle MakeGroupHeaderDefaults()
	{
		FWB_ToolsHeaderStyle Style;
		Style.Size = 13.f;
		Style.Typeface = TEXT("Bold");
		Style.TextColor = FLinearColor(FColor(0xA7, 0x8B, 0xFA));
		Style.CountColor = FLinearColor(FColor(0x9A, 0xA1, 0xAB));
		Style.BandColor = FLinearColor(FColor(0x26, 0x2A, 0x31));
		Style.LetterSpacing = 40;
		Style.MarginTop = 8.f;
		Style.MarginBottom = 0.f;
		Style.PaddingV = 4.f;
		Style.PaddingH = 8.f;
		return Style;
	}
};

/**
 * Visual charter of the WB Tools (design-outils-debug-ia.md, validated 2026-11-29; devis harmonisation-wb-tools): colors, fonts, text sizes, radii
 * and spacings of every WB Tools panel and of the future in-game overlay, plus the settings of the AI debug tools (God View, labels, 3D layers).
 * One asset (DA_ToolsStyle_Default, Project Settings > Editor > WB Tools > Style) read by all of them: never a color in a widget.
 * Sizes in pixels of the mockup at 100 %.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Tools"))
class WRECKINGBALL_API UWB_ToolsStyleProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ---- Surfaces ----

	/** Background of the panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Surfaces")
	FLinearColor Background = FLinearColor(FColor(0x15, 0x17, 0x1B));

	/** Cards, blocks, toolbar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Surfaces")
	FLinearColor Surface = FLinearColor(FColor(0x1D, 0x20, 0x25));

	/** Buttons, hover tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Surfaces")
	FLinearColor SurfaceRaised = FLinearColor(FColor(0x26, 0x2A, 0x31));

	/** Outline of the cards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Surfaces")
	FLinearColor Border = FLinearColor(FColor(0x2C, 0x30, 0x37));

	/** Outline of the buttons and selectors. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Surfaces")
	FLinearColor ControlBorder = FLinearColor(FColor(0x3A, 0x3F, 0x48));

	/** Line between two rows of a list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Surfaces")
	FLinearColor RowSeparator = FLinearColor(FColor(0x23, 0x27, 0x2D));

	/** Background of the in-game overlay (labels and menu over the game), with its opacity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Surfaces")
	FLinearColor OverlayBackground = FLinearColor(0.0056f, 0.0060f, 0.0080f, 0.87f);

	// ---- Text ----

	/** Main text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Text")
	FLinearColor TextPrimary = FLinearColor(FColor(0xE6, 0xE8, 0xEB));

	/** Reasons, labels of the card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Text")
	FLinearColor TextSecondary = FLinearColor(FColor(0x9A, 0xA1, 0xAB));

	/** Numbers, branches not evaluated. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Text")
	FLinearColor TextDim = FLinearColor(FColor(0x6E, 0x76, 0x81));

	/** Link and key data (type of a log entry). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Text")
	FLinearColor Link = FLinearColor(FColor(0x7F, 0xB2, 0xFF));

	/** Dark text on a full colored control (chosen position of a switch). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|Text")
	FLinearColor TextOnColor = FLinearColor(FColor(0x11, 0x11, 0x11));

	// ---- States ----

	/** Active: dot, selection, chosen mode, Forced position. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor Active = FLinearColor(FColor(0xA7, 0x8B, 0xFA));

	/** Background of the active or selected row (with a left stripe in Active). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor ActiveBackground = FLinearColor(FColor(0x24, 0x1D, 0x3D));

	/** Cut by the debug (square, Off position, struck title); in the other WB Tools, a warning or a setting that cuts something. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor Cut = FLinearColor(FColor(0xF5, 0xC5, 0x24));

	/** Must not stay like this: invalid input, key in conflict, layout error, map committed in gym mode (ring shape). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor Error = FLinearColor(FColor(0xF8, 0x71, 0x71));

	/** Condition true (check mark of the hover); in the other WB Tools, a success or a valid state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor ConditionTrue = FLinearColor(FColor(0x7E, 0xE2, 0xA8));

	/** Condition false: ring of the branch, and the Auto position of a switch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor ConditionFalse = FLinearColor(FColor(0x8B, 0x92, 0x9C));

	/** Title of a branch whose condition is false. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor ConditionFalseTitle = FLinearColor(FColor(0xC9, 0xCD, 0xD3));

	/** Dot of a branch not evaluated. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor NotEvaluated = FLinearColor(FColor(0x3A, 0x3F, 0x48));

	// ---- Fonts (SIL OFL, licences next to the font files) ----

	/** Text font (Inter), a Font asset with the typefaces Regular, Medium, SemiBold, Bold. Empty: the default editor font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts", meta = (AllowedClasses = "/Script/Engine.Font"))
	TSoftObjectPtr<UObject> TextFont;

	/** Font of the key names, tags, values and times (JetBrains Mono), typefaces Regular and Medium. Empty: the default editor mono font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts", meta = (AllowedClasses = "/Script/Engine.Font"))
	TSoftObjectPtr<UObject> MonoFont;

	/** Bot name (bold). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts|Sizes", meta = (ClampMin = "6"))
	float BotNameSize = 20.f;

	/** Title of the panel (bold). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts|Sizes", meta = (ClampMin = "6"))
	float TitleSize = 15.f;

	/** Body text and branch titles (semi-bold). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts|Sizes", meta = (ClampMin = "6"))
	float BodySize = 13.f;

	/** Reasons, card, log. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts|Sizes", meta = (ClampMin = "6"))
	float SmallSize = 12.f;

	/** Section titles (capitals, spaced). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts|Sizes", meta = (ClampMin = "6"))
	float SectionSize = 11.f;

	/** Slate font size of one pixel of the mockup (Slate sizes are points: 0.75 at 96 dpi). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fonts|Sizes", meta = (ClampMin = "0.1"))
	float PixelToFontSize = 0.75f;

	// ---- WB Tools headers (amendment of the devis harmonisation-wb-tools; the AI Inspector keeps SectionSize) ----

	/** Section titles of the WB Tools panels (LEVELS, DEBUG KEYS, GYM, MASTER TAGS...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WB Tools Headers")
	FWB_ToolsHeaderStyle ToolSectionTitle = FWB_ToolsHeaderStyle::MakeSectionTitleDefaults();

	/** Group headers inside the lists of the WB Tools panels (OFFICIAL LEVELS (6), GYMS, a command category...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WB Tools Headers")
	FWB_ToolsHeaderStyle GroupHeader = FWB_ToolsHeaderStyle::MakeGroupHeaderDefaults();

	// ---- Shapes and spacing ----

	/** Radius of the buttons, selectors and tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	float ControlRadius = 4.f;

	/** Radius of the cards and the hover tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	float CardRadius = 6.f;

	/** Radius of the menu of the in-game overlay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	float MenuRadius = 8.f;

	/** Size of the state shape of a branch (disc, ring, square). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	float StateShapeSize = 12.f;

	/** Width of the ring of a false branch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	float RingWidth = 2.f;

	/** Width of the left stripe of the active or selected row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	float ActiveStripeWidth = 3.f;

	/** Smallest step of the spacing grid (4: steps of 4 / 8 / 12 / 16). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	float SpacingStep = 4.f;

	/** Vertical margin of a row of the ladder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	float LadderRowPaddingV = 10.f;

	/** Horizontal margin of a row of the ladder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	float LadderRowPaddingH = 16.f;

	/** Indent of a sub-decision, per level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	float IndentPerLevel = 20.f;

	/** Smallest height of a clickable target in the panel (mouse). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	float MinClickHeight = 28.f;

	/** Width of the bot list (left column). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	float BotListWidth = 280.f;

	/** Width of the bot card (right column). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing")
	float CardColumnWidth = 330.f;

	/** Height kept under the active row of the priority ladder for its unfolded decision: the ladder keeps the same size whatever the decision. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing", meta = (ClampMin = "0"))
	float LadderExpandHeight = 120.f;

	/** Height of the decision log, which scrolls inside it: the panel keeps the same size when entries come in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spacing", meta = (ClampMin = "60"))
	float LogHeight = 260.f;

	// ---- Toasts of the WB Tools panels (devis systematisation-wb-tools) ----

	/** Seconds a success or warning toast stays in its panel before it fades. Error toasts stay until clicked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toasts", meta = (ClampMin = "0.5", Units = "Seconds"))
	float ToastExpireSeconds = 4.f;

	/** Seconds of the fade-out of a toast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toasts", meta = (ClampMin = "0", Units = "Seconds"))
	float ToastFadeSeconds = 0.6f;

	/** Width of a toast in its panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toasts", meta = (ClampMin = "120"))
	float ToastWidth = 360.f;

	/** Distance between the toasts and the corner of the panel, above the status zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toasts", meta = (ClampMin = "0"))
	float ToastMargin = 12.f;

	/** Toasts in the bottom-left corner of the panel (true) or the bottom-right corner (false). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toasts")
	bool bToastsOnLeft = false;

	/** Most toasts shown at once in a panel: the oldest one leaves when a new one comes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toasts", meta = (ClampMin = "1"))
	int32 MaxToasts = 4;

	/** Seconds of the editor toast (bottom-right of the editor) used when the panel of the tool is closed (MCP call). Errors stay longer: twice this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toasts", meta = (ClampMin = "0.5", Units = "Seconds"))
	float EditorToastSeconds = 5.f;

	// ---- God View (lot 3) ----

	/** God View starts orthographic (true) or in perspective. The toolbar switches it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View")
	bool bGodViewOrthographic = true;

	/** Height of the God View above the highest point of the field, in cm (orthographic; the perspective backs off to fit the field). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "100", Units = "Centimeters"))
	float GodViewHeight = 3000.f;

	/** Margin around the field when the God View frames it, as a share of its size (0.1 = 10 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "0"))
	float GodViewFramingMargin = 0.08f;

	/** Width / height of the God View, to fit the field (16:9 like the game camera). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "0.5"))
	float GodViewAspectRatio = 1.7778f;

	/** Field of view of the God View in perspective, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "10", ClampMax = "120", Units = "Degrees"))
	float GodViewPerspectiveFOV = 50.f;

	/** Zoom of one mouse wheel notch (1.15: 15 % closer or farther). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "1.01"))
	float GodViewZoomStep = 1.15f;

	/** Closest zoom, as a share of the automatic framing (0.2: five times closer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "0.05"))
	float GodViewZoomMin = 0.2f;

	/** Farthest zoom, as a share of the automatic framing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "1"))
	float GodViewZoomMax = 2.5f;

	/** Left click in the God View: the bot nearest to the mouse ray within this distance (cm) is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "God View", meta = (ClampMin = "10", Units = "Centimeters"))
	float GodViewPickRadius = 150.f;

	// ---- World labels (lot 3) ----

	/** Height of the bot labels above the character, in cm. The overhead texts of a character are stacked from the highest one asked (no overlap). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World labels", meta = (Units = "Centimeters"))
	float LabelHeight = 190.f;

	/** Size of the bot labels (1 = the debug text size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World labels", meta = (ClampMin = "0.3"))
	float LabelFontScale = 1.1f;

	// ---- 3D layers (lot 5) ----

	/**
	 * Look of each 3D layer: two colors, height above the measured lines, thickness and mark size. Each layer has its own colors and height, so the
	 * wall fan, the shot lines and the pass line never draw on top of each other. A layer missing here is not drawn (warning in the log).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	TMap<EWB_AIDebugLayer, FWB_AIDebugLayerStyle> LayerStyles = MakeDefaultLayerStyles();

	/** Default look of the layers (class defaults of LayerStyles). */
	static TMap<EWB_AIDebugLayer, FWB_AIDebugLayerStyle> MakeDefaultLayerStyles();

	// ---- Tests (lot 6) ----

	/** Free ball at a point: height above the point where the ball is dropped, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tests", meta = (ClampMin = "0", Units = "Centimeters"))
	float FreeBallDropHeight = 60.f;
};

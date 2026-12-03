#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_AIDebugStyleProfile.generated.h"

/**
 * Visual charter of the AI debug tools (design-outils-debug-ia.md, validated 2026-11-29): colors, fonts, text sizes, radii and spacings of the
 * WB Tools AI Inspector panel and of the future in-game overlay. One asset (DA_AIDebugStyle_Default) read by both: never a color in a widget.
 * Sizes in pixels of the mockup at 100 %.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Tools"))
class WRECKINGBALL_API UWB_AIDebugStyleProfile : public UPrimaryDataAsset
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

	/** Cut by the debug: square, Off position, struck title. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors|States")
	FLinearColor Cut = FLinearColor(FColor(0xF5, 0xC5, 0x24));

	/** Condition true (check mark of the hover). */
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

	/** Height of the bot labels above the character, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World labels", meta = (Units = "Centimeters"))
	float LabelHeight = 190.f;

	/** Size of the bot labels (1 = the debug text size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World labels", meta = (ClampMin = "0.3"))
	float LabelFontScale = 1.1f;

	// ---- 3D layers (lot 5) ----

	/** Free ray or line (shot line, pass line, grid ray not blocked). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	FLinearColor LayerClear = FLinearColor(FColor(0x7E, 0xE2, 0xA8));

	/** Blocked ray or line (by an object, an enemy or a wall). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	FLinearColor LayerBlocked = FLinearColor(FColor(0xF8, 0x71, 0x71));

	/** NavMesh path of the Path vs wall layer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	FLinearColor LayerPath = FLinearColor(FColor(0x7F, 0xB2, 0xFF));

	/** Straight way through the wall of the Path vs wall layer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	FLinearColor LayerWallWay = FLinearColor(FColor(0xF5, 0xC5, 0x24));

	/** Line to the marking target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	FLinearColor LayerTarget = FLinearColor(FColor(0xA7, 0x8B, 0xFA));

	/** Box of a wall remembered as unbreakable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	FLinearColor LayerUnbreakable = FLinearColor(FColor(0xF8, 0x71, 0x71));

	/** Mark of a destruction token holder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers")
	FLinearColor LayerToken = FLinearColor(FColor(0xF5, 0xC5, 0x24));

	/** Thickness of the lines of the 3D layers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "3D layers", meta = (ClampMin = "0"))
	float LayerThickness = 2.f;

	// ---- Tests (lot 6) ----

	/** Free ball at a point: height above the point where the ball is dropped, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tests", meta = (ClampMin = "0", Units = "Centimeters"))
	float FreeBallDropHeight = 60.f;
};

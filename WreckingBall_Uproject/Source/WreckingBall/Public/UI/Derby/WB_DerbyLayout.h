#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Fonts/SlateFontInfo.h"
#include "GameplayTagContainer.h"
#include "WB_DerbyLayout.generated.h"

class UTexture2D;

/**
 * One slanted shape of the Derby scoreboard (bar, score box, clock), drawn by an instance of M_UI_DerbyShape. Every value is in Slate units
 * of the 1920 x 1080 frame, for the LEFT side of the screen: the right side is its mirror around the middle (x = 960).
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_DerbyShape
{
	GENERATED_BODY()

	/** Top-left corner of the image that draws the shape. It is larger than the shape: the outline and the solid shadow need room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FVector2D BoxPosition = FVector2D::ZeroVector;

	/** Size of the image that draws the shape (outline and shadow included). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FVector2D BoxSize = FVector2D(100.0, 100.0);

	/** Top-left corner of the shape on screen. Its Y is the top side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FVector2D TopLeft = FVector2D::ZeroVector;

	/** Top-right corner of the shape on screen. The top side is flat: its Y is ignored, Top Left gives it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FVector2D TopRight = FVector2D::ZeroVector;

	/** Bottom-right corner of the shape on screen. The bottom side is flat: its Y is ignored, Bottom Left gives it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FVector2D BottomRight = FVector2D::ZeroVector;

	/** Bottom-left corner of the shape on screen. Its Y is the bottom side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FVector2D BottomLeft = FVector2D::ZeroVector;

	/** Width of the outline, centered on the edge of the shape (OutlineWidth of the material). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style", meta = (ClampMin = "0"))
	float OutlineWidth = 6.f;

	/** Distance from the edge to the fill (FillInset of the material). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style", meta = (ClampMin = "0"))
	float FillInset = 3.f;

	/** Distance from the edge to the middle of the thin team-colored line of the score boxes (RingInset of the material). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style", meta = (ClampMin = "0"))
	float RingInset = 7.5f;

	/** Width of the thin team-colored line of the score boxes (RingWidth of the material). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style", meta = (ClampMin = "0"))
	float RingWidth = 4.5f;

	/** Screen Y where the darker bottom band starts (score boxes, clock). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style")
	float BandY = 0.f;

	/** Screen Y of the white highlight line (score boxes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style")
	float HighlightY = 0.f;

	/** Width of the white highlight line (score boxes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style", meta = (ClampMin = "0"))
	float HighlightWidth = 6.f;
};

/** One text of the Derby scoreboard: its box on screen (left side, Slate units of the 1920 x 1080 frame) and its look. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_DerbyText
{
	GENERATED_BODY()

	/** Top-left corner of the text box. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FVector2D Position = FVector2D::ZeroVector;

	/** Size of the text box. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FVector2D Size = FVector2D(100.0, 50.0);

	/** Font, size (pixels of the mockup x 0.75), italic (Skew Amount 0.25), outline and fixed-width digits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FSlateFontInfo Font;

	/** Text color, from the UI palette. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (Categories = "UI.Color"))
	FGameplayTag Color;

	/** Offset of the solid ink shadow. (0, 0) = no shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FVector2D ShadowOffset = FVector2D::ZeroVector;
};

/**
 * Measures and states of the Derby scoreboard (DA_DerbyLayout_Default, devis ui-match, section 5): the widget holds no value of its own.
 * Slate units of the 1920 x 1080 frame. Positions are those of the left side; GetMirroredPosition and GetShapeLayout give the right side.
 * The entrance after GO! (HudIntro) is a Widget Animation: its keys live in the widget. Team colors come from UWB_TeamLibrary::GetTeamDefinition.
 * The game reads the asset set in Project Settings > Game > Wrecking Ball UI, through UWB_UILibrary::GetDerbyLayout.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.UI"))
class WRECKINGBALL_API UWB_DerbyLayout : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Size of the 16:9 frame every position is measured in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frame")
	FVector2D FrameSize = FVector2D(1920.0, 1080.0);

	/** Team shown on the left side of the screen (0 = red side, 1 = blue side). The other team is on the right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Frame", meta = (ClampMin = "0", ClampMax = "1"))
	int32 LeftTeamIndex = 1;

	/** Team bar: starts past the edge of the screen, slanted end near the score box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	FWB_DerbyShape Bar;

	/** Score box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	FWB_DerbyShape ScoreBox;

	/** Clock, in the middle between the two score boxes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	FWB_DerbyShape Clock;

	/** Distance down of the solid shadow of every shape. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (ClampMin = "0"))
	float ShadowOffsetY = 7.5f;

	/** Fill of the score boxes and the clock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (Categories = "UI.Color"))
	FGameplayTag BoxFillColor;

	/** Bottom band of the score boxes and the clock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (Categories = "UI.Color"))
	FGameplayTag BoxBandColor;

	/** Outlines and solid shadows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes", meta = (Categories = "UI.Color"))
	FGameplayTag InkColor;

	/** Bar: screen X where the team color starts to turn into the light team color, and screen X where it is fully light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shapes")
	FVector2D BarGradientRange = FVector2D(600.0, 738.0);

	/** Halftone of the bars: distance between two dots, X along a row, Y between two rows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Halftone")
	FVector2D HalftonePitch = FVector2D(13.5, 11.7);

	/** Halftone of the bars: shift of every other row, as a share of the X pitch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Halftone", meta = (ClampMin = "0", ClampMax = "1"))
	float HalftoneStagger = 0.5f;

	/** Halftone of the bars: radius of the dots at the outer end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Halftone", meta = (ClampMin = "0"))
	float HalftoneRadiusMax = 6.3f;

	/** Halftone of the bars: distance from the outer end where the dots have shrunk to nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Halftone", meta = (ClampMin = "1"))
	float HalftoneFadeLength = 648.f;

	/** Halftone of the bars: shape of the shrink. 1 = straight line; above 1, the curve measured on the mockup (1.4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Halftone", meta = (ClampMin = "0.1"))
	float HalftoneFadePower = 1.4f;

	/** Team name, on the bar (aligned toward the score box). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Texts")
	FWB_DerbyText TeamName;

	/** Score, centered in the score box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Texts")
	FWB_DerbyText Score;

	/** Time left (m:ss), centered in the clock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Texts")
	FWB_DerbyText Time;

	/** Time left: width of the box of each digit. The digits of the font differ in width: one box each keeps the clock still while it runs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Texts", meta = (ClampMin = "1"))
	float TimeDigitWidth = 32.f;

	/** Time left: width of the box of the colon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Texts", meta = (ClampMin = "1"))
	float TimeColonWidth = 16.f;

	/** Size of one bust (field players only, never the goalkeeper). It is cut by the bottom of the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Busts")
	FVector2D BustSize = FVector2D(126.0, 126.0);

	/** Top-left corner of the outermost bust. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Busts")
	FVector2D BustPosition = FVector2D(21.0, 3.0);

	/** Distance from a bust to the next one, toward the center of the screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Busts")
	float BustSpacing = 135.f;

	/** Entrance after GO!: seconds before the outermost bust starts to rise (the bars are in place by then). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Busts", meta = (ClampMin = "0.01", Units = "Seconds"))
	float BustEntranceDelay = 0.64f;

	/** Entrance after GO!: extra seconds before each next bust, from the outermost one to the one nearest the center. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Busts", meta = (ClampMin = "0", Units = "Seconds"))
	float BustEntranceStagger = 0.07f;

	/** Badge shown in place of a bust (no portrait): radius of the team-colored disc, centered in the bust. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Initials Badge", meta = (ClampMin = "1"))
	float BadgeRadius = 51.f;

	/** Badge: width of the ink outline of the disc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Initials Badge", meta = (ClampMin = "0"))
	float BadgeOutlineWidth = 6.f;

	/** Badge: font of the initials, centered in the disc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Initials Badge")
	FSlateFontInfo InitialsFont;

	/** Badge: color of the initials. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Initials Badge", meta = (Categories = "UI.Color"))
	FGameplayTag InitialsColor;

	/** Badge: offset of the solid ink shadow of the initials. (0, 0) = no shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Initials Badge")
	FVector2D InitialsShadowOffset = FVector2D(0.0, 4.5);

	/** Gamer tag: widest size of the pill, centered under its bust. A longer name is cut with an ellipsis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags", meta = (ClampMin = "1"))
	float TagMaxWidth = 132.f;

	/** Gamer tag: screen Y of the top of the pill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags")
	float TagY = 141.f;

	/** Gamer tag: height of the pill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags", meta = (ClampMin = "1"))
	float TagHeight = 28.5f;

	/** Gamer tag: corner radius of the pill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags", meta = (ClampMin = "0"))
	float TagCornerRadius = 12.f;

	/** Gamer tag: space between the edge of the pill and the name (X on each side, Y above and below). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags")
	FVector2D TagPadding = FVector2D(10.5, 3.0);

	/** Gamer tag of a human: font. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags")
	FSlateFontInfo TagFont;

	/** Gamer tag of a human: color of the name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags", meta = (Categories = "UI.Color"))
	FGameplayTag TagColor;

	/** Gamer tag of a human: opacity of the ink pill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags", meta = (ClampMin = "0", ClampMax = "1"))
	float TagOpacity = 0.82f;

	/** Gamer tag of a bot: font (italic). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags")
	FSlateFontInfo BotTagFont;

	/** Gamer tag of a bot: color of the name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags", meta = (Categories = "UI.Color"))
	FGameplayTag BotTagColor;

	/** Gamer tag of a bot: opacity of the ink pill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gamer Tags", meta = (ClampMin = "0", ClampMax = "1"))
	float BotTagOpacity = 0.55f;

	/** Ball carrier: width of the white outline around the bust. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball Carrier", meta = (ClampMin = "0"))
	float CarrierOutlineWidth = 3.75f;

	/** Ball carrier: size of the ball icon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball Carrier")
	FVector2D CarrierIconSize = FVector2D(39.0, 39.0);

	/** Ball carrier: top-left corner of the ball icon, measured from the top-left corner of the bust (left side of the screen). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball Carrier")
	FVector2D CarrierIconOffset = FVector2D(108.0, 30.0);

	/** Ball carrier: width of the white ring around the gamer tag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball Carrier", meta = (ClampMin = "0"))
	float CarrierTagRingWidth = 3.f;

	/** Ball carrier: icon of the ball. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball Carrier")
	TObjectPtr<UTexture2D> CarrierIcon = nullptr;

	/** Ball carrier: color of the outline around the bust and of the ring around the gamer tag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball Carrier", meta = (Categories = "UI.Color"))
	FGameplayTag CarrierColor;

	/** Final seconds: the clock changes color and pulses when this many seconds are left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Seconds", meta = (ClampMin = "0", Units = "Seconds"))
	float FinalSecondsThreshold = 15.f;

	/** Final seconds: color of the digits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Seconds", meta = (Categories = "UI.Color"))
	FGameplayTag FinalSecondsColor;

	/** Final seconds: scale of the digits at the top of a pulse (1 = no pulse). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Seconds", meta = (ClampMin = "1"))
	float FinalSecondsPulseScale = 1.12f;

	/** Final seconds: length of one pulse, up and back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Final Seconds", meta = (ClampMin = "0.05", Units = "Seconds"))
	float FinalSecondsPulsePeriod = 1.f;

	/** Goal: scale of the score box of the scoring team at the top of its bounce. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal", meta = (ClampMin = "1"))
	float GoalBoxScale = 1.45f;

	/** Goal: seconds for the score box to grow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal", meta = (ClampMin = "0.01", Units = "Seconds"))
	float GoalGrowDuration = 0.17f;

	/** Goal: seconds for the score box to come back to its size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal", meta = (ClampMin = "0.01", Units = "Seconds"))
	float GoalSettleDuration = 0.31f;

	/** Goal: distance the "+1" rises while it fades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal")
	float GoalPlusOneRise = 51.f;

	/** Goal: width of the halo around the score box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal", meta = (ClampMin = "0"))
	float GoalHaloWidth = 9.f;

	/** Goal: color of the halo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal", meta = (Categories = "UI.Color"))
	FGameplayTag GoalHaloColor;

	/** Goal: look and place of the "+1" at the start of its rise (left side of the screen). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal")
	FWB_DerbyText GoalPlusOne;

	/** Goal: seconds for the "+1" to rise and fade, once the score box is at its largest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal", meta = (ClampMin = "0.01", Units = "Seconds"))
	float GoalPlusOneFadeDuration = 0.67f;

	/** Goal: seconds for the halo to fade, once the score box is at its largest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Goal", meta = (ClampMin = "0.01", Units = "Seconds"))
	float GoalHaloFadeDuration = 0.55f;

	/** Place of a widget on the right side of the screen: mirror, around the middle of the frame, of a widget of size Size at Position on the left side. */
	UFUNCTION(BlueprintPure, Category = "UI|Derby")
	FVector2D GetMirroredPosition(FVector2D Position, FVector2D Size) const;

	/** Top-left corner of a bust. Index 0 = the outermost one. bRightSide: mirrored place, on the right side of the screen. */
	UFUNCTION(BlueprintPure, Category = "UI|Derby")
	FVector2D GetBustPosition(int32 Index, bool bRightSide) const;

	/**
	 * Place of the image of Shape, and the trapezoid values of its M_UI_DerbyShape instance. The material mirrors the drawing itself on the
	 * right side (MirrorX), so the trapezoid values are the same on both sides.
	 * @param Shape One of the shapes of this asset.
	 * @param bRightSide True: place of the mirrored image, on the right side of the screen.
	 * @param OutPosition Top-left corner of the image in the 1920 x 1080 frame.
	 * @param OutSize Size of the image, also the BoxSize parameter of the material.
	 * @param OutTrapEdges TrapEdges parameter: left X and right X (both at the top), top Y, bottom Y, measured from the corner of the image.
	 * @param OutTrapSlopes TrapSlopes parameter: X moved per unit of Y going down, for the left side and the right side.
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Derby")
	void GetShapeLayout(const FWB_DerbyShape& Shape, bool bRightSide, FVector2D& OutPosition, FVector2D& OutSize, FLinearColor& OutTrapEdges, FLinearColor& OutTrapSlopes) const;
};

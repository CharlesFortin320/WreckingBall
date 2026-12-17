#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_UIMotion.generated.h"

class UCurveFloat;

/** Easing shape of a UI tween (devis main-menu-hub, section 4.1). */
UENUM(BlueprintType)
enum class EWB_UIEase : uint8
{
	/** Constant speed. */
	Linear UMETA(DisplayName = "Linear"),
	/** Fast start, soft stop (cubic). */
	EaseOut UMETA(DisplayName = "Ease Out"),
	/** Soft start and soft stop (cubic). */
	EaseInOut UMETA(DisplayName = "Ease In Out"),
	/** Goes a little past the end, then settles (Overshoot sets how far). */
	BackOut UMETA(DisplayName = "Back Out"),
	/** Lands and bounces a few times, like a dropped toy. */
	BounceOut UMETA(DisplayName = "Bounce Out")
};

/** Widget property a tween drives (UWB_MotionPlayer::PlayWidgetTween). */
UENUM(BlueprintType)
enum class EWB_WidgetTweenProperty : uint8
{
	/** Render scale (X, Y). */
	Scale UMETA(DisplayName = "Scale"),
	/** Render translation in Slate units (X, Y; Y goes down). */
	Translation UMETA(DisplayName = "Translation"),
	/** Render opacity (X only, 0 to 1). */
	Opacity UMETA(DisplayName = "Opacity")
};

/** Timing of one UI tween: length and easing. Values live in DA_UIMotion_Hub. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_UITween
{
	GENERATED_BODY()

	/** Length in seconds, on real time (also while the game is paused). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tween", meta = (ClampMin = "0.01", Units = "Seconds"))
	float Duration = 0.2f;

	/** Easing shape. Ignored when Curve is set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tween")
	EWB_UIEase Ease = EWB_UIEase::EaseOut;

	/** How far Back Out goes past the end. 0 = no overshoot; 1.7 = classic back-out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tween", meta = (ClampMin = "0", EditCondition = "Ease == EWB_UIEase::BackOut"))
	float Overshoot = 1.70158f;

	/** Optional curve (time 0 to 1, value 0 to 1) that replaces Ease, for a hand-made shape. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tween")
	TObjectPtr<UCurveFloat> Curve = nullptr;

	/** Eased value of Alpha (0 to 1). Can leave 0..1 with Back Out. */
	float Evaluate(float Alpha) const;
};

/**
 * Timings of the hub UI kit (DA_UIMotion_Hub, devis main-menu-hub, section 4.1): every duration, easing, distance and scale of its animations.
 * The game reads the asset set in Project Settings > Game > Wrecking Ball UI, through UWB_UILibrary::GetUIMotion.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.UI"))
class WRECKINGBALL_API UWB_UIMotion : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Hub button: scale-up when it takes the focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button")
	FWB_UITween ButtonFocus;

	/** Hub button: scale reached when focused (1 = no change). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta = (ClampMin = "0.5"))
	float ButtonFocusScale = 1.05f;

	/** Input hint bar (WBP_InputHintBar): slide in from the bottom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint Bar")
	FWB_UITween HintBarSlide;

	/** Input hint bar: distance of the slide, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hint Bar")
	float HintBarSlideDistance = 80.f;

	/** Toast: drop and bounce when it appears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toast")
	FWB_UITween ToastEnter;

	/** Toast: rise and fade when it leaves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toast")
	FWB_UITween ToastExit;

	/** Toast: seconds on screen, from the end of the drop to the start of the exit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toast", meta = (ClampMin = "0.1", Units = "Seconds"))
	float ToastLifetime = 2.5f;

	/** Toast: most toasts shown at once; the next ones wait their turn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toast", meta = (ClampMin = "1"))
	int32 ToastMaxVisible = 3;

	/** Toast: height of the drop (enter) and of the rise (exit), in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toast")
	float ToastDropDistance = 60.f;

	/** Pop-up: fade-in of the veil. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Popup")
	FWB_UITween PopupVeil;

	/** Pop-up: scale-in of the card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Popup")
	FWB_UITween PopupCard;

	/** Pop-up: scale of the card at the start of its scale-in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Popup", meta = (ClampMin = "0"))
	float PopupCardStartScale = 0.8f;

	/** Timer ring: one pulse (scale up and back), played once per second near the end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timer Ring")
	FWB_UITween TimerPulse;

	/** Timer ring: scale at the top of a pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timer Ring", meta = (ClampMin = "1"))
	float TimerPulseScale = 1.12f;

	/** Timer ring: the pulses start when this many seconds are left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timer Ring", meta = (ClampMin = "0", Units = "Seconds"))
	float TimerPulseThreshold = 10.f;

	/** Tab bar (WBP_TabBar): slide of the underline to the active tab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab Bar")
	FWB_UITween TabUnderline;

	/** Station menu (WBP_StationMenu_Base): slide in from the free side of the screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station Menu")
	FWB_UITween StationMenuSlide;

	/** Station menu: distance of the slide, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station Menu")
	float StationMenuSlideDistance = 400.f;

	/** Station prompt (WBP_StationPrompt3D): pop when it appears (scale from 0 to 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station Prompt")
	FWB_UITween PromptPop;

	/** Station prompt: one up-and-down float (looped while shown). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station Prompt")
	FWB_UITween PromptFloat;

	/** Station prompt: height of the float, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station Prompt")
	float PromptFloatHeight = 6.f;

	/** Pause menu (WBP_PauseMenu): fade-in of the veil and of the card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pause")
	FWB_UITween PauseFade;

	/** Studio splash (WBP_StudioSplash): fade-in of the studio card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome")
	FWB_UITween StudioSplashFadeIn;

	/** Studio splash: seconds the card stays fully shown, between its fade-in and fade-out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome", meta = (ClampMin = "0", Units = "Seconds"))
	float StudioSplashHold = 1.5f;

	/** Studio splash: fade-out of the studio card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome")
	FWB_UITween StudioSplashFadeOut;

	/** Welcome screen (WBP_Accueil): one half of the "Press Start" pulse (grow, then the same back; looped). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome")
	FWB_UITween WelcomePromptPulse;

	/** Welcome screen: scale at the top of the "Press Start" pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome", meta = (ClampMin = "1"))
	float WelcomePromptPulseScale = 1.07f;

	/** Welcome logo (WBP_AccueilLogo): pop from LogoStartScale to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome")
	FWB_UITween LogoPop;

	/** Welcome logo: scale at the start of the pop (devis: 0.0001). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome", meta = (ClampMin = "0"))
	float LogoStartScale = 0.0001f;

	/** Welcome logo: settle from 1 to LogoSettleScale after the pop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome")
	FWB_UITween LogoSettle;

	/** Welcome logo: scale it settles at (devis: 0.95). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome", meta = (ClampMin = "0"))
	float LogoSettleScale = 0.95f;

	/** Welcome logo: seconds it holds at LogoSettleScale before its fade-out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome", meta = (ClampMin = "0", Units = "Seconds"))
	float LogoHold = 1.2f;

	/** Welcome logo: fade-out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome")
	FWB_UITween LogoFade;

	/** Welcome logo: seconds after the fade-out before the hub takes over (the player appears). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Welcome", meta = (ClampMin = "0", Units = "Seconds"))
	float LogoEndDelay = 0.24f;

	/** Cosmetic station column (WBP_CosmeticColumn): slide in from the bottom of the screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FWB_UITween CosmeticColumnSlide;

	/** Cosmetic station column: distance of the slide, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic", meta = (ClampMin = "0"))
	float CosmeticColumnSlideDistance = 600.f;

	/** Cosmetic station column: delay added before the slide of each local player after P1 (P2 waits this long, P3 twice as long...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic", meta = (ClampMin = "0", Units = "Seconds"))
	float CosmeticColumnStagger = 0.05f;

	/** Cosmetic item (WBP_CosmeticItem): scale-up of the icon when it takes the focus (a back-out ease gives the bounce); the same back when it loses it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FWB_UITween CosmeticItemFocus;

	/** Cosmetic item: scale of the icon while focused (1 = no change). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic", meta = (ClampMin = "0.5"))
	float CosmeticItemFocusScale = 1.08f;

	/** Cosmetic item: "poof" when the piece is equipped, from CosmeticEquipPopScale back to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FWB_UITween CosmeticEquipPop;

	/** Cosmetic item: scale of the icon at the start of the equip "poof". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic", meta = (ClampMin = "0.5"))
	float CosmeticEquipPopScale = 1.2f;

	/** Match launch: entrance of the vote card and of the player panels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch")
	FWB_UITween LaunchCardSlide;

	/** Match launch: distance the cards slide from, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch", meta = (ClampMin = "0"))
	float LaunchCardSlideDistance = 300.f;

	/** Match launch: the green or red mark stamped on a player who answered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch")
	FWB_UITween LaunchVoteStamp;

	/** Match launch: scale the mark starts from when it is stamped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch", meta = (ClampMin = "0.01"))
	float LaunchVoteStampScale = 2.2f;

	/** Match launch: length of the shake of the vote card when the launch is cancelled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch", meta = (ClampMin = "0.01", Units = "s"))
	float LaunchCancelShakeDuration = 0.45f;

	/** Match launch: largest sideways offset of the cancel shake, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch", meta = (ClampMin = "0"))
	float LaunchCancelShakeAmplitude = 18.f;

	/** Match launch: back-and-forth moves per second of the cancel shake. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch", meta = (ClampMin = "0"))
	float LaunchCancelShakeFrequency = 9.f;

	/** Match launch: time the vote stays on screen after a refusal or a missing answer, before the players get their characters back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch", meta = (ClampMin = "0.01", Units = "s"))
	float LaunchCancelHold = 1.5f;

	/** Match launch: entrance of "Ready!" and of each number of the 3-2-1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch")
	FWB_UITween LaunchCountdownPop;

	/** Match launch: scale "Ready!" and the numbers start from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch", meta = (ClampMin = "0.01"))
	float LaunchCountdownPopScale = 0.2f;

	/** Team choice: slide of the token of a player to another place (a back-out ease gives the small overshoot). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Teams")
	FWB_UITween LaunchTokenSlide;

	/** Team choice: fade of the "Full" cover on the side of a full team. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Teams")
	FWB_UITween LaunchTeamFullFade;

	/** Team choice: length of the shake of the token when the player pushes toward a full team. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Teams", meta = (ClampMin = "0.01", Units = "s"))
	float LaunchTokenShakeDuration = 0.25f;

	/** Team choice: largest sideways offset of that shake, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Teams", meta = (ClampMin = "0"))
	float LaunchTokenShakeAmplitude = 10.f;

	/** Team choice: back-and-forth moves per second of that shake. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Teams", meta = (ClampMin = "0"))
	float LaunchTokenShakeFrequency = 12.f;

	/** Map choice: sideways slide from a map picture to the next one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Maps")
	FWB_UITween LaunchMapSlide;

	/** Map choice: "Ready!" stamped on the panel of a player who locked its map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Maps")
	FWB_UITween LaunchMapStamp;

	/** Map choice: scale "Ready!" starts from when it is stamped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Maps", meta = (ClampMin = "0.01"))
	float LaunchMapStampScale = 2.2f;

	/** Draw: how the frame slows down. Time 0 to 1 = the roll (Draw Roll Duration of DA_LaunchRules), value 0 to 1 = share of the jumps done. Must end at 1. Without a curve, the frame goes straight to the winner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw")
	TObjectPtr<UCurveFloat> LaunchDrawSlowdown = nullptr;

	/** Draw: fewest jumps of the frame before it stops. A few more are added so that it ends on the winner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw", meta = (ClampMin = "0"))
	int32 LaunchDrawMinJumps = 12;

	/** Draw: seconds for the three dots of "And the map is..." to appear, then start again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw", meta = (ClampMin = "0.01", Units = "s"))
	float LaunchDrawDotsPeriod = 1.2f;

	/** Draw: bounce of the winning map when the frame stops (a back-out ease gives the bounce). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw")
	FWB_UITween LaunchDrawWinnerBounce;

	/** Draw: scale of the winning map after its bounce. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw", meta = (ClampMin = "0.5"))
	float LaunchDrawWinnerScale = 1.1f;

	/** Draw: fade of the losing maps when the frame stops. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw")
	FWB_UITween LaunchDrawLoserFade;

	/** Draw: opacity of the losing maps, which also turn grey (1 = no fade). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw", meta = (ClampMin = "0", ClampMax = "1"))
	float LaunchDrawLoserOpacity = 0.45f;

	/** Return to the center of the hub: slide of the badge from the edge of the image to the arrival point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recall")
	FWB_UITween RecallSlide;

	/** Return to the center: bend of the path of the badge, as a share of its length (0 = straight line). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recall", meta = (ClampMin = "-1", ClampMax = "1"))
	float RecallPathBend = 0.15f;

	/** Return to the center: fade-out of the badge once the character is there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recall")
	FWB_UITween RecallBadgeFade;
};

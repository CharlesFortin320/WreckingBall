#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UI/Motion/WB_UIMotion.h"
#include "WB_LoadingScreenData.generated.h"

class UUserWidget;

/**
 * Settings of the loading screen shown between the hub and a match (devis loading-screen, section 4.1): widget, timings, tips, colors.
 * The single place for the loading screen settings (DA_LoadingScreen_Default, set in Project Settings > Game > Wrecking Ball UI).
 * Read by UWB_LoadingScreenSubsystem and by the loading widgets.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design"))
class WRECKINGBALL_API UWB_LoadingScreenData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Loading settings set in Project Settings > Game > Wrecking Ball UI. None, with a warning in the log, when the setting is empty. */
	UFUNCTION(BlueprintPure, Category = "Loading", meta = (DisplayName = "Get Loading Screen Data"))
	static const UWB_LoadingScreenData* GetLoadingScreenData();

	// ---- Screen ----

	/** Widget shown on top of everything while the session travels (WBP_LoadingScreen). Empty: no loading screen, with a warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen")
	TSoftClassPtr<UUserWidget> LoadingWidgetClass;

	/** Simple screen of the way back from a match to the hub (plan blue, spinner, "Back home"). Empty: no screen on the way back, with a warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen")
	TSoftClassPtr<UUserWidget> ReturnToHubWidgetClass;

	/** Shortest time the screen stays up, in seconds, so it never flickers (a short local load). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen", meta = (ClampMin = "0", Units = "s"))
	float MinDisplayTime = 1.5f;

	/**
	 * Longest wait of the server for the players, in seconds. Beyond it, a network player who never reached the map is replaced by a bot (his card
	 * shows Dropped); one who reached it but whose image is not ready yet is let in (his own screen stays until his image is ready). A player of
	 * the server's machine is never forced Ready.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen", meta = (ClampMin = "1", Units = "s"))
	float MaxWaitTime = 30.f;

	/**
	 * Longest wait of this machine for its first complete image once the map is there, in seconds: the screen stays while the render
	 * pipelines (PSO) of the map compile, so no mesh pops in under the countdown (a cold driver cache needs about 2 s on Soccerfield).
	 * Beyond it the loading is stalled: the screen shows StalledMessage, P1 can wait again or go back to the hub.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen", meta = (ClampMin = "1", Units = "s"))
	float ImageReadyMaxWaitTime = 15.f;

	/** Message of a stalled loading (ImageReadyMaxWaitTime ran out on this machine), shown by the loading widget with the choices. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen")
	FText StalledMessage = NSLOCTEXT("WB_Loading", "StalledMessage", "The map takes longer than expected to get ready.");

	/** Fade of the whole screen when it appears, in seconds (real time). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen", meta = (ClampMin = "0", Units = "s"))
	float FadeInDuration = 0.2f;

	/** Fade of the whole screen when it leaves, in seconds (real time). The players get their inputs back at its end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Screen", meta = (ClampMin = "0", Units = "s"))
	float FadeOutDuration = 0.3f;

	// ---- Progress ----

	/** How often a client sends its map load percentage to the server, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Progress", meta = (ClampMin = "0.05", Units = "s"))
	float ProgressReportInterval = 0.25f;

	/** Smallest change of the load percentage (in points) worth sending to the server. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Progress", meta = (ClampMin = "1", ClampMax = "100"))
	int32 ProgressReportStep = 5;

	// ---- Teams and cards ----

	/** Team shown on the left, with its goal net on the left of the field (0 or 1). The other team is on the right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams", meta = (ClampMin = "0", ClampMax = "1"))
	int32 LeftTeam = 1;

	/** Avatar label of a local player of this machine; {0} is its number (P1 to P4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FText LocalPlayerLabelFormat;

	/** Avatar label of a bot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FText BotLabel;

	/** Name shown on the card of a bot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FText BotDisplayName;

	/** Color of the "Ready" state of a card (text and check badge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FLinearColor ReadyColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("1F7A40")));

	/** Color of the "Connecting" state of a card (text and small spinner). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FLinearColor ConnectingColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("9A5A00")));

	/** Color of the "Dropped" state of a card (the player left during the load). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FLinearColor DroppedColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("8A8A8A")));

	/** Color of the name of a bot on its card (paler than a human name). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FLinearColor BotNameColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("6B5A48")));

	/** Slant of the name of a bot (fake italic: the display font has no italic). 0 = straight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams", meta = (ClampMin = "0", ClampMax = "0.5"))
	float BotNameSkew = 0.15f;

	/** Distance a card travels when it slides in from its side of the screen, in Slate units (1080p layout). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams", meta = (ClampMin = "0"))
	float CardSlideDistance = 160.f;

	/** Length and easing of the slide of one card when the screen appears (real time). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams")
	FWB_UITween CardSlideTween;

	/** Delay between two cards sliding in from their side when the screen appears, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams", meta = (ClampMin = "0", Units = "s"))
	float CardSlideStagger = 0.05f;

	/** Scale of the "pop" of a card when it becomes Ready (goes from this scale back to 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams", meta = (ClampMin = "1"))
	float ReadyPopScale = 1.15f;

	/** Duration of the "pop" of a card when it becomes Ready, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Teams", meta = (ClampMin = "0", Units = "s"))
	float ReadyPopDuration = 0.2f;

	// ---- Tips ----

	/** Tips shown in the bottom band (from ST_UI_Loading), drawn at random without showing the same one twice in a row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Tips")
	TArray<FText> Tips;

	/** How long a tip stays, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Tips", meta = (ClampMin = "1", Units = "s"))
	float TipDuration = 6.f;

	/** Cross-fade between two tips, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Tips", meta = (ClampMin = "0", Units = "s"))
	float TipFadeDuration = 0.2f;

	// ---- Field ----

	/** Background color of the screen (blueprint blue). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Field")
	FLinearColor BlueprintBackground = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("1D4F8A")));

	/** Color of the thin background grid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Field")
	FLinearColor GridColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("3B6EA8")));

	/** Color of the lines of the generic field. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Field")
	FLinearColor FieldLineColor = FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("DFF0FF")));

	/** Time the field lines take to draw themselves when the screen appears, in seconds (ease-out). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Field", meta = (ClampMin = "0", Units = "s"))
	float FieldDrawDuration = 2.4f;

	/** Turns per second of the spinners. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Field", meta = (ClampMin = "0"))
	float SpinnerTurnsPerSecond = 1.f;
};

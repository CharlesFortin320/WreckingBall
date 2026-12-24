#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WB_MatchFlowSettings.generated.h"

/**
 * Rhythm of the match flow (devis flow-match, lots F1-F2; DA_MatchFlow_Default, set in Project Settings > Game > Wrecking Ball Session).
 * The steps that play a motion sequence (countdown, OUT!, SCORE!, goal transition) wait until the host's screen says the sequence is over;
 * the timings here are the margins around them and the length of the steps without animation (fade, black screen, whistle, end).
 * The single place for these timings: BP_SoccerGamemode and AWB_GameState_Base read them here.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Match"))
class WRECKINGBALL_API UWB_MatchFlowSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * Fallback of a step that plays a sequence: when the host's screen has not said the sequence is over after its Duration (Motion Set)
	 * plus this margin, the match goes on anyway (minimized window, no overlay). Real seconds: scaled by the game speed.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow|Sequence", meta = (ClampMin = "0", Units = "Seconds"))
	float SequenceTimeoutMargin = 1.f;

	/**
	 * Hold after the end of a sequence, before the next step starts (e.g. UI.Motion.Score: time on the empty screen before the fade).
	 * A group missing from the map: no hold. Real seconds: scaled by the game speed.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow|Sequence", meta = (Categories = "UI.Motion"))
	TMap<FGameplayTag, float> HoldAfterSequence;

	/** Length of the fade to black before the players are put back in place, and of the fade back after. Sent to every machine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow|Kickoff", meta = (ClampMin = "0", Units = "Seconds"))
	float ScreenFadeDuration = 0.25f;

	/** Color of the fade to black. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow|Kickoff")
	FLinearColor ScreenFadeColor = FLinearColor::Black;

	/** Black screen between the two fades, while the players are put back in place and the new ball appears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow|Kickoff", meta = (ClampMin = "0", Units = "Seconds"))
	float KickoffBlackHoldDuration = 1.5f;

	/** After the fade back, before the whistle gives the control back to the players. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow|Kickoff", meta = (ClampMin = "0", Units = "Seconds"))
	float KickoffWhistleDelay = 2.f;

	/** End of the match clock: time of the end announcement before the results screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flow|End", meta = (ClampMin = "0", Units = "Seconds"))
	float EndAnnouncementDuration = 3.f;

	/** Hold after the end of a sequence of Group (HoldAfterSequence), 0 when the group has none. */
	UFUNCTION(BlueprintPure, Category = "Match|Flow", meta = (ReturnDisplayName = "Seconds"))
	float GetHoldAfterSequence(FGameplayTag Group) const;

	/**
	 * Match flow settings of the project (Project Settings > Game > Wrecking Ball Session > Match Flow). None, with a warning in the log, when
	 * the setting is empty: the caller must then cancel its action.
	 */
	UFUNCTION(BlueprintPure, Category = "Match|Flow")
	static const UWB_MatchFlowSettings* GetMatchFlowSettings();
};

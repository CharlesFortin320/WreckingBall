#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WB_MotionSet.generated.h"

class USoundBase;
class UUserWidget;

/** A key moment of a motion sequence (impact, stamp, burst...) and the sound played at that moment. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_MotionCue
{
	GENERATED_BODY()

	/**
	 * Name of the moment (e.g. Impact, Stamp, Burst), also given to the OnMotionCue dispatcher of WBP_MotionBase. Goal transitions also need
	 * Covered (the screen is as hidden as it gets: the fade to black ends there) and Uncovered (the transition starts to leave: the fade back
	 * ends there); the players are put back in place in between.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	FName Moment;

	/** Seconds since the start of the sequence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue", meta = (ClampMin = "0", Units = "Seconds"))
	float Time = 0.f;

	/** Sound played at that moment. Empty: no sound, the moment is still announced. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cue")
	TObjectPtr<USoundBase> Sound = nullptr;
};

/** One version of a motion sequence (e.g. the OUT! stamp): its widget, its length, its chance to be drawn and its sounds. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_MotionVariant
{
	GENERATED_BODY()

	/** Widget that plays the sequence, a child of WBP_MotionBase. Empty: this version is never drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant")
	TSubclassOf<UUserWidget> Widget;

	/** Length of the sequence, on real time (also while the game is paused). For the countdown: length of one number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant", meta = (ClampMin = "0.05", Units = "Seconds"))
	float Duration = 1.f;

	/** Chance to be drawn, compared with the other versions of the group (2 = twice as often as 1). 0 = never drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/** Key moments of the sequence and their sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Variant", meta = (TitleProperty = "Moment"))
	TArray<FWB_MotionCue> Cues;
};

/** The versions of one kind of sequence (countdown, OUT!, SCORE!, goal transition): one is drawn each time. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_MotionGroup
{
	GENERATED_BODY()

	/** Versions of the sequence. Empty: nothing plays for this kind of event. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group", meta = (TitleProperty = "Widget"))
	TArray<FWB_MotionVariant> Variants;

	/** True: the version that has just played is not drawn again right away, when there is another one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group")
	bool bAvoidRepeat = true;
};

/**
 * Motion sequences of the match UI (DA_MotionSet_Default, devis ui-match, lot 4): the versions of the countdown, OUT!, SCORE! and goal
 * transitions, with their lengths, chances and sounds. WBP_MotionOverlay draws one with the seed sent by AWB_GameState_Base, so that every
 * machine shows the same one. The game reads the asset set in Project Settings > Game > Wrecking Ball UI, through UWB_UILibrary::GetMotionSet.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.UI"))
class WRECKINGBALL_API UWB_MotionSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Sequences by kind: UI.Motion.Countdown, UI.Motion.Out, UI.Motion.Score, UI.Motion.GoalTransition. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion", meta = (Categories = "UI.Motion", ForceInlineRow))
	TMap<FGameplayTag, FWB_MotionGroup> Groups;

	/** Sequences placed on a point of the field (OUT!): smallest distance to the edges of the 16:9 frame, as a share of its width and height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0", ClampMax = "0.5"))
	float ScreenMargin = 0.05f;

	/**
	 * Sequences placed on a point of the field (OUT!): band along each edge of the 16:9 frame, as a share of its width and height. A point in
	 * the bottom band puts the word above it, in the top band below it; in the left band to its right, in the right band to its left. Between
	 * the bands, the word sits above the point, centered on it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0", ClampMax = "0.5"))
	float EdgeZone = 0.25f;

	/** True when Group has at least one version that can be drawn (widget set, weight above zero). */
	UFUNCTION(BlueprintPure, Category = "UI|Motion")
	bool HasVariants(FGameplayTag Group) const;

	/**
	 * Draws a version of Group by weight. The same Seed and PreviousIndex always give the same version. Returns false when the group has none.
	 * @param Group Kind of sequence (UI.Motion.*).
	 * @param Seed Seed sent with the match event (AWB_GameState_Base).
	 * @param PreviousIndex Index drawn the last time for this group, -1 the first time (see Avoid Repeat).
	 * @param OutVariant The drawn version.
	 * @param OutIndex Its index in the group, to give back as PreviousIndex the next time. -1 when nothing was drawn.
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Motion", meta = (ReturnDisplayName = "Found"))
	bool PickVariant(FGameplayTag Group, int32 Seed, int32 PreviousIndex, FWB_MotionVariant& OutVariant, int32& OutIndex) const;

	/**
	 * The version of Group at Index, as drawn by the server (AWB_GameState_Base::GetMotionVariant). Returns false when the index is not a
	 * version that can be drawn (no widget, weight zero, out of range).
	 */
	UFUNCTION(BlueprintPure, Category = "UI|Motion", meta = (ReturnDisplayName = "Found"))
	bool GetVariant(FGameplayTag Group, int32 Index, FWB_MotionVariant& OutVariant) const;
};

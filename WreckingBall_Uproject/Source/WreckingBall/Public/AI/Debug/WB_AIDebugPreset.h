#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "WB_AIDebugPreset.generated.h"

/**
 * Debug configuration of the field AI (debug-tools devis, lot 6): switches and coordinator locks, Solo / Mute, seed of the draws, 3D layers, labels
 * and hidden overhead text channels.
 * Saved from the AI Inspector (Tests page, Save current as preset) or the MCP tool SaveAIDebugPreset; applied from the same places, or when a gym
 * starts (UWB_GymDefinition::bApplyAIDebugPreset). Bots are kept by name: a Bot scope entry is applied when that bot starts.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Tools"))
class WRECKINGBALL_API UWB_AIDebugPreset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Switches (AI.Branch.*, AI.Measure.*, AI.Draw.*, AI.Keeper.*) and coordinator locks (AI.Coord.*) that are not on Auto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Switches", meta = (TitleProperty = "{Tag} {Mode} ({Scope} {BotName})"))
	TArray<FWB_AIDebugPresetGate> Gates;

	/** Bots muted (display name without spaces, e.g. RedLeft): paused, they take no decision. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	TArray<FString> MutedBots;

	/** Solo bot (display name without spaces): every other field bot is muted. Empty: no Solo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	FString SoloBot;

	/** True: the seed of the draws is set to Seed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draws")
	bool bApplySeed = true;

	/** Seed of the draws (same seed, same sequence of draws). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draws", meta = (EditCondition = "bApplySeed"))
	int32 Seed = 0;

	/** 3D layers turned on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Display")
	TArray<EWB_AIDebugLayer> Layers;

	/** True: the layers show every field bot; false: only the selected bot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Display")
	bool bLayersForAllBots = false;

	/** World labels of the bots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Display")
	EWB_AILabelMode LabelMode = EWB_AILabelMode::Off;

	/** Channels of the texts above the characters that are hidden (Debug.Overhead.*). Empty: every channel shown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Display", meta = (Categories = "Debug.Overhead"))
	FGameplayTagContainer HiddenOverheadChannels;
};

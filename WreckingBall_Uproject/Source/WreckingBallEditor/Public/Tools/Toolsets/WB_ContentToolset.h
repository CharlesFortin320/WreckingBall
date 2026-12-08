// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Tools/Collections/WB_CollectionsLibrary.h"
#include "Tools/DebugKeys/WB_DebugKeysLibrary.h"
#include "ToolsetRegistry/ToolsetDefinition.h"

#include "WB_ContentToolset.generated.h"

/**
 * WB Tools of the project content for the MCP agent (devis systematisation-wb-tools): collection tags and local collections, debug keys and
 * WB.* commands, and the WB Tools Python scripts (Content/Python/WBTools), the same tools as the WB Tools > Content and Debug menus.
 */
UCLASS(BlueprintType, Hidden)
class UWB_ContentToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/** Collection tags written on an asset itself (Blueprint or Data Asset), without the inherited ones. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static FGameplayTagContainer GetCollectionTags(UObject* Asset);

	/**
	 * Writes the collection tags (Collection.*) of a Blueprint or Data Asset; several allowed, empty removes them. Save the asset after.
	 * Tag every new Data Asset class (PDA) this way, or with meta WBCollection on a C++ class, then run UpdateCollections.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static bool SetCollectionTags(UObject* Asset, const FGameplayTagContainer& Tags);

	/** Lists what UpdateCollections would change in the local collections of this editor. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static FWB_CollectionsReport PreviewCollections();

	/** Builds the local collections of this editor from the collection tags (checked master tags only). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static FWB_CollectionsReport UpdateCollections();

	/** Scans the project for keyboard event nodes of Blueprints and WB.* console commands, with descriptions and conflicts. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug Keys")
	static TArray<FWB_DebugKeyEntry> GetDebugKeys();

	/**
	 * Writes the description of a debug key in the comment of its Blueprint node. Save the Blueprint after.
	 * @param Asset Blueprint package of the entry (GetDebugKeys).
	 * @param NodeGuid Node of the entry (GetDebugKeys).
	 * @param Description One line that says what the key does.
	 * @return Success, or Error with the reason (node not found: call GetDebugKeys again).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug Keys")
	static FWB_ToolResult SetDebugKeyDescription(const FString& Asset, FGuid NodeGuid, const FString& Description);

	/**
	 * Runs one of the project's WB Tools Python scripts in the editor (Content/Python/WBTools/<ScriptName>), for the steps that need the
	 * open editor (moving actors between levels...). Only the files of that folder can run.
	 * @param ScriptName File name in Content/Python/WBTools, e.g. build_level_template.py.
	 * @return True when the script was found and started (its log lines are in the Output Log).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Scripts")
	static bool RunWBToolsScript(const FString& ScriptName);
};

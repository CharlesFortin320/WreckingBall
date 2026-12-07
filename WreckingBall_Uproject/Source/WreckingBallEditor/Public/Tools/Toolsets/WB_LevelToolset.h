// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/FieldLayout/WB_FieldLayoutLibrary.h"
#include "Tools/Gym/WB_GymSelectorLibrary.h"
#include "Tools/LevelCreator/WB_LevelCreatorLibrary.h"
#include "Tools/SortLevel/WB_SortLevelLibrary.h"
#include "ToolsetRegistry/ToolsetDefinition.h"

#include "WB_LevelToolset.generated.h"

class UWB_GymDefinition;

/**
 * WB Tools of the open map for the MCP agent (devis systematisation-wb-tools): Create Level, Sort Level, Field Layout and Gym Mode, the same tools
 * as the WB Tools > Level and Gym menus. They work on the map open in the editor: save it before Create Level, sort it after placing actors.
 */
UCLASS(BlueprintType, Hidden)
class UWB_LevelToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/** Checks a level code (3 digits = official, 3 letters = gym) and name, and lists the packages Create Level would make. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Create Level")
	static FWB_NewLevelCheck CheckNewLevel(const FString& Code, const FString& Name);

	/** Creates a level from the template and opens it (never overwrites). Save the open map before calling: no save prompt here. Returns the result. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Create Level")
	static FWB_ToolResult CreateLevel(const FString& Code, const FString& Name);

	/**
	 * Lists what Sort Level would change in the open map (Outliner folder and sub-level of each actor), without changing anything.
	 * Rules come from Project Settings > Editor > WB Tools. Grouped and attached actors are listed in SkippedGroups and never moved.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Sort Level")
	static FWB_SortLevelReport PreviewSortLevel();

	/** Sorts the open map: sets the Outliner folders and moves actors to their sub-level. Run PreviewSortLevel first, save the map after. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Sort Level")
	static FWB_SortLevelReport ApplySortLevel();

	/** Field layout of the open map (BP_FieldLayout: bands Upper / Center / Lower, zone of each team) and its validation problems. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport GetFieldLayoutState();

	/** Finds the field layout of the open map, or creates it (folder and sub-level from the Sort Level rules). Save the map after. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport CreateFieldLayout();

	/**
	 * Writes the default field layout of the open map: bands in thirds between the two goals, one zone box per half, a neutral space.
	 * Creates the layout when the map has none. Save the map after.
	 * @param bOverwrite Must be true to replace the splines and boxes of an existing layout.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport GenerateDefaultFieldLayout(bool bOverwrite);

	/** Validates the field layout of the open map (same checks as Map Check). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport ValidateFieldLayout();

	/** Turns the in-game debug of the field layout on or off (WB.FieldLayout.Debug): band ribbons and the band / zone of every character during Play. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport SetFieldLayoutDebug(bool bEnabled);

	/** Gym state of the open map: gym mode on or off, BP_GymSettings, chosen gym, warnings. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Gym")
	static FWB_GymModeState GetGymModeState();

	/** Every gym definition (DA_Gym_*) of the project, sorted by GymName. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Gym")
	static TArray<UWB_GymDefinition*> GetGymDefinitions();

	/**
	 * Turns gym mode on or off in the open map.
	 * @param bEnabled On: GameMode Override = gym GameMode, BP_GymSettings found or created. Off: the previous GameMode Override comes back.
	 * @param Gym Gym written in BP_GymSettings when turning on. None keeps the current one.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Gym")
	static FWB_GymModeState SetGymModeEnabled(bool bEnabled, UWB_GymDefinition* Gym);

	/** Personal preference of this editor: every Play In Editor starts with the Player 1 camera (true) or the normal start camera (false). Never saved in a map. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Gym")
	static FWB_GymModeState SetPlayer1Camera(bool bPlayer1Camera);
};

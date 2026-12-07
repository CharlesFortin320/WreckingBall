// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/AIBuilder/WB_AIBuilderLibrary.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "Tools/Collections/WB_CollectionsLibrary.h"
#include "Tools/DebugKeys/WB_DebugKeysLibrary.h"
#include "Tools/FieldLayout/WB_FieldLayoutLibrary.h"
#include "Tools/Gym/WB_GymSelectorLibrary.h"
#include "Tools/LevelCreator/WB_LevelCreatorLibrary.h"
#include "Tools/SortLevel/WB_SortLevelLibrary.h"
#include "ToolsetRegistry/ToolsetDefinition.h"

#include "WB_ToolsToolset.generated.h"

class UWB_GymDefinition;

/**
 * WB Tools for the MCP agent (devis wb-tools): the same tools as the WB Tools editor menu. Sort Level after placing actors,
 * the gym mode of the open map, and the list of debug keys. They all work on the map open in the editor.
 */
UCLASS(BlueprintType, Hidden)
class UWB_ToolsToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/**
	 * Lists what Sort Level would change in the open map (Outliner folder and sub-level of each actor), without changing anything.
	 * Rules come from Project Settings > Editor > WB Tools. Grouped and attached actors are listed in SkippedGroups and never moved.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Sort Level")
	static FWB_SortLevelReport PreviewSortLevel();

	/** Sorts the open map: sets the Outliner folders and moves actors to their sub-level. Run PreviewSortLevel first, save the map after. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Sort Level")
	static FWB_SortLevelReport ApplySortLevel();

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

	/** Scans the project for keyboard event nodes of Blueprints and WB.* console commands, with descriptions and conflicts. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug Keys")
	static TArray<FWB_DebugKeyEntry> GetDebugKeys();

	/**
	 * Writes the description of a debug key in the comment of its Blueprint node. Save the Blueprint after.
	 * @param Asset Blueprint package of the entry (GetDebugKeys).
	 * @param NodeGuid Node of the entry (GetDebugKeys).
	 * @param Description One line that says what the key does.
	 */
	/** Checks a level code (3 digits = official, 3 letters = gym) and name, and lists the packages Create Level would make. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Create Level")
	static FWB_NewLevelCheck CheckNewLevel(const FString& Code, const FString& Name);

	/** Creates a level from the template and opens it (never overwrites). Save the open map before calling: no save prompt here. Returns the report. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Create Level")
	static FString CreateLevel(const FString& Code, const FString& Name);

	/**
	 * Runs one of the project's WB Tools Python scripts in the editor (Content/Python/WBTools/<ScriptName>), for the steps that need the
	 * open editor (moving actors between levels...). Only the files of that folder can run.
	 * @param ScriptName File name in Content/Python/WBTools, e.g. build_level_template.py.
	 * @return True when the script was found and started (its log lines are in the Output Log).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Scripts")
	static bool RunWBToolsScript(const FString& ScriptName);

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

	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug Keys")
	static bool SetDebugKeyDescription(const FString& Asset, FGuid NodeGuid, const FString& Description);

	/**
	 * Builds BB_FieldPlayer, BT_Lancer and BT_FieldPlayer (devis IA champ) from Config/WBTools/FieldPlayerAI.json and saves them.
	 * The trees are rebuilt from scratch: change the description, never the assets. Run it outside PIE.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_AIBuildReport BuildFieldPlayerAI();

	/** Field bots of the running PIE, with their card (band, task, mode, zone, target, energy, tokens, pause). Empty outside PIE. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static TArray<FWB_AIBotCard> GetAIBots();

	/**
	 * Decision snapshot of a field bot of the running PIE: the root branches with their state and reason, the active chain and its conditions.
	 * @param BotName Display name without spaces (e.g. RedLeft, from GetAIBots) or the actor name of the bot or of its pawn.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_AIDecisionSnapshot GetAIBotSnapshot(const FString& BotName);

	/**
	 * Decision log of a field bot of the running PIE, as a Markdown table (oldest first).
	 * @param BotName Display name without spaces (e.g. RedLeft) or the actor name of the bot or of its pawn.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString GetAIBotLog(const FString& BotName);

	/**
	 * Running PIE: gives a field bot the nearest free object through the real grab command, with the reason of the throw (BT_Lancer branch).
	 * @param BotName Display name without spaces (e.g. RedLeft) or the actor name of the bot or of its pawn.
	 * @param Context None (team situation: Attack or Defense default), ClearPath, Sentinel, DefenseHarass or ScoutHarass.
	 * @param SizeRank Size of the object: 1 Small, 2 Medium, 3 Large, 4 XLarge; -1 any.
	 * @return Name of the object given, empty when none (reason in the log of the bot).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString GiveObjectToAIBot(const FString& BotName, const FString& Context, int32 SizeRank = -1);

	/**
	 * Running PIE: camera of the AI Inspector.
	 * @param Camera Ball, Player1 to Player4 (a human of the match; refused when absent), SelectedBot (follows the selected bot) or GodView (top view framed on the Field Layout; wheel zoom, right drag pan, left click selects).
	 * @param Orthographic God View only: 1 orthographic, 0 perspective, -1 keeps it.
	 * @param bResetFraming God View only: back to the automatic framing.
	 * @return What was done, or why not.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAIInspectorCamera(const FString& Camera, int32 Orthographic = -1, bool bResetFraming = false);

	/**
	 * Running PIE: selects a bot, field bot or goalkeeper (camera Selected bot, labels in focus, Bot scope of the switches, layers of the selected bot).
	 * @param BotName Display name without spaces (e.g. RedLeft) or the actor name of the bot or of its pawn.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SelectAIBot(const FString& BotName);

	/**
	 * Running PIE: sets a debug switch of the field AI or a lock of the coordinator.
	 * @param Tag AI.Branch.*, AI.Measure.*, AI.Draw.*, AI.Coord.* (Band, Task, Target, Tokens, WallMemory) or AI.Keeper.* (goalkeeper branches and measures Threat, AtPost, ShieldCoverage).
	 * @param Mode Auto, Off or Forced.
	 * @param Scope Bot, Team or All.
	 * @param BotName Bot of the Bot scope (empty: the selected bot).
	 * @param TeamIndex Team of the Team scope (0 or 1).
	 * @param Value Forced measure value, or forced result: draw option, band 1 Upper / 2 Center / 3 Lower, task 1 Scout / 2 Support / 3 Sentinel / 4 Blocker, tokens, enemy number (AI.Coord.Target).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAIGate(const FString& Tag, const FString& Mode, const FString& Scope, const FString& BotName, int32 TeamIndex = -1, float Value = 0.f);

	/** Running PIE: Reset all to Auto (switches, locks, Solo, Mute, pauses). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString ResetAIGates();

	/**
	 * Running PIE: pauses or resumes bots, goalkeepers included (paused: they stand, keep the ball and their object).
	 * @param Bots A bot name, team0, team1 or all.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAIBotPaused(const FString& Bots, bool bPaused);

	/**
	 * Running PIE: lets paused bots take exactly one decision, then pauses them again.
	 * @param Bots A bot name, team0, team1 or all.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString StepAIBot(const FString& Bots);

	/**
	 * Running PIE: Solo on a bot (every other one is muted: paused, no decision). Empty BotName: Solo off.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAISolo(const FString& BotName);

	/** Running PIE: mutes or unmutes a bot (muted: paused, no decision). Empty BotName: the selected bot. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAIBotMuted(const FString& BotName, bool bMuted);

	/**
	 * Running PIE: turns a 3D layer of the AI debug on or off.
	 * @param Layer FieldLayout, GoalGrid, ShotLines, WallFan, PathVsWall, PassLine, MarkTarget, UnbreakableWalls, Tokens, Destination (path being followed) or Perception (sight cone and what it sees).
	 * @param ForAllBots 1 every bot, 0 the selected bot, -1 keeps it.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAIDebugLayer(const FString& Layer, bool bOn, int32 ForAllBots = -1);

	/** Running PIE: world labels of the bots (name and active branch). Mode: Off, Focus (selected bot) or All. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAILabels(const FString& Mode);

	/**
	 * Hides or shows a channel of the debug texts above the characters (kept in Editor Preferences, applied to the running PIE and to every next Play).
	 * @param Channel AILabel, Role, Band, Brain, Goalkeeper, State (or Debug.Overhead.<name>), or all.
	 * @param bHidden True hides the channel, false shows it.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetOverheadChannel(const FString& Channel, bool bHidden);

	/**
	 * Running PIE: provokes a situation through the same path as the real event.
	 * @param Event GiveBall, FreeBallAt, PassToBot (the carrier of the team passes to the bot), Go, Stun, EnergyEmpty, EnergyFull or WallUnbreakable.
	 * @param BotName Bot concerned (empty: the selected bot).
	 * @param Point FreeBallAt only: where the ball drops.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString TriggerAIEvent(const FString& Event, const FString& BotName, FVector Point);

	/** Running PIE: seed of the draws of the field AI (same seed, same sequence of draws). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SetAISeed(int32 Seed);

	/** Running PIE: saves the current debug configuration (switches, locks, Solo / Mute, seed, layers, labels) as DA_AIDebugPreset_<Name>. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString SaveAIDebugPreset(const FString& Name);

	/** Running PIE: applies a debug preset (name with or without DA_AIDebugPreset_). Every current debug setting goes back to Auto first. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString ApplyAIDebugPreset(const FString& Name);

	/** Running PIE: active debug settings (switches, locks, Solo, Mute, pauses), one line each; also the presets of the preset folder. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FString GetAIDebugSettings();

	/**
	 * Running PIE: game speed of the match (global time dilation), as WB.Debug.GameSpeed and the AI Inspector slider.
	 * @param Speed 1 normal, 0.5 half speed; clamped to the limits of Project Settings > Game > WB Debug. Negative: only reads the current speed.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug")
	static FString SetGameSpeed(float Speed);
};

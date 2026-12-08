// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/AIBuilder/WB_AIBuilderLibrary.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "ToolsetRegistry/ToolsetDefinition.h"

#include "WB_AIToolset.generated.h"

/**
 * WB Tools of the field AI for the MCP agent (devis systematisation-wb-tools): builds the field player AI, and during Play In Editor reads and
 * drives the bots like the AI Inspector (snapshot, log, switches, pause, step, layers, labels, events, presets, game speed).
 * Every action returns the common FWB_ToolResult: Success with what it did, Error with why not.
 */
UCLASS(BlueprintType, Hidden)
class UWB_AIToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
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
	 * Decision log of a field bot of the running PIE: the result, and the log as a Markdown table (oldest first).
	 * @param BotName Display name without spaces (e.g. RedLeft) or the actor name of the bot or of its pawn.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_AIBotLogReport GetAIBotLog(const FString& BotName);

	/**
	 * Running PIE: gives a field bot the nearest free object through the real grab command, with the reason of the throw (BT_Lancer branch).
	 * @param BotName Display name without spaces (e.g. RedLeft) or the actor name of the bot or of its pawn.
	 * @param Context None (team situation: Attack or Defense default), ClearPath, Sentinel, DefenseHarass or ScoutHarass.
	 * @param SizeRank Size of the object: 1 Small, 2 Medium, 3 Large, 4 XLarge; -1 any.
	 * @return Success with the object given (its path in the message), or Error when none (reason in the log of the bot).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult GiveObjectToAIBot(const FString& BotName, const FString& Context, int32 SizeRank = -1);

	/**
	 * Running PIE: camera of the AI Inspector.
	 * @param Camera Ball, Player1 to Player4 (a human of the match; refused when absent), SelectedBot (follows the selected bot) or GodView (top view framed on the Field Layout; wheel zoom, right drag pan, left click selects).
	 * @param Orthographic God View only: 1 orthographic, 0 perspective, -1 keeps it.
	 * @param bResetFraming God View only: back to the automatic framing.
	 * @return Success with what was done, or Error with why not.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetAIInspectorCamera(const FString& Camera, int32 Orthographic = -1, bool bResetFraming = false);

	/**
	 * Running PIE: selects a bot, field bot or goalkeeper (camera Selected bot, labels in focus, Bot scope of the switches, layers of the selected bot).
	 * @param BotName Display name without spaces (e.g. RedLeft) or the actor name of the bot or of its pawn.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SelectAIBot(const FString& BotName);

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
	static FWB_ToolResult SetAIGate(const FString& Tag, const FString& Mode, const FString& Scope, const FString& BotName, int32 TeamIndex = -1, float Value = 0.f);

	/** Running PIE: Reset all to Auto (switches, locks, Solo, Mute, pauses). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult ResetAIGates();

	/**
	 * Running PIE: pauses or resumes bots, goalkeepers included (paused: they stand, keep the ball and their object).
	 * @param Bots A bot name, team0, team1 or all.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetAIBotPaused(const FString& Bots, bool bPaused);

	/**
	 * Running PIE: lets paused bots take exactly one decision, then pauses them again.
	 * @param Bots A bot name, team0, team1 or all.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult StepAIBot(const FString& Bots);

	/**
	 * Running PIE: Solo on a bot (every other one is muted: paused, no decision). Empty BotName: Solo off.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetAISolo(const FString& BotName);

	/** Running PIE: mutes or unmutes a bot (muted: paused, no decision). Empty BotName: the selected bot. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetAIBotMuted(const FString& BotName, bool bMuted);

	/**
	 * Running PIE: turns a 3D layer of the AI debug on or off.
	 * @param Layer FieldLayout, GoalGrid, ShotLines, WallFan, PathVsWall, PassLine, MarkTarget, UnbreakableWalls, Tokens, Destination (path being followed) or Perception (sight cone and what it sees).
	 * @param ForAllBots 1 every bot, 0 the selected bot, -1 keeps it.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetAIDebugLayer(const FString& Layer, bool bOn, int32 ForAllBots = -1);

	/** Running PIE: world labels of the bots (name and active branch). Mode: Off, Focus (selected bot) or All. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetAILabels(const FString& Mode);

	/**
	 * Hides or shows a channel of the debug texts above the characters (kept in Editor Preferences, applied to the running PIE and to every next Play).
	 * @param Channel AILabel, Role, Band, Brain, Goalkeeper, State (or Debug.Overhead.<name>), or all.
	 * @param bHidden True hides the channel, false shows it.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetOverheadChannel(const FString& Channel, bool bHidden);

	/**
	 * Running PIE: provokes a situation through the same path as the real event.
	 * @param Event GiveBall, FreeBallAt, PassToBot (the carrier of the team passes to the bot), Go, Stun, EnergyEmpty, EnergyFull or WallUnbreakable.
	 * @param BotName Bot concerned (empty: the selected bot).
	 * @param Point FreeBallAt only: where the ball drops.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult TriggerAIEvent(const FString& Event, const FString& BotName, FVector Point);

	/** Running PIE: seed of the draws of the field AI (same seed, same sequence of draws). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SetAISeed(int32 Seed);

	/** Running PIE: saves the current debug configuration (switches, locks, Solo / Mute, seed, layers, labels) as DA_AIDebugPreset_<Name>. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult SaveAIDebugPreset(const FString& Name);

	/** Running PIE: applies a debug preset (name with or without DA_AIDebugPreset_). Every current debug setting goes back to Auto first. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult ApplyAIDebugPreset(const FString& Name);

	/** Running PIE: active debug settings (switches, locks, Solo, Mute, pauses), one line each; also the presets of the preset folder. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|AI")
	static FWB_ToolResult GetAIDebugSettings();

	/**
	 * Running PIE: game speed of the match (global time dilation), as WB.Debug.GameSpeed and the AI Inspector slider.
	 * @param Speed 1 normal, 0.5 half speed; clamped to the limits of Project Settings > Game > WB Debug. Negative: only reads the current speed.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug")
	static FWB_ToolResult SetGameSpeed(float Speed);
};

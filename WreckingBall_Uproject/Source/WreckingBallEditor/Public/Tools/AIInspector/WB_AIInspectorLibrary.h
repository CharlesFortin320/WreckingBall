// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "Tools/Framework/WB_ToolResult.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "WB_AIInspectorLibrary.generated.h"

class AController;
class UWB_AIDebugSubsystem;
class UWorld;

/** Decision log of a bot for the MCP tools: the common result and the log as a Markdown table. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_AIBotLogReport
{
	GENERATED_BODY()

	/** Success with the bot name, or Error with why there is no log. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	FWB_ToolResult Result;

	/** Decision log as a Markdown table (oldest first). Empty on error. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	FString Log;
};

/** A goalkeeper shown read-only in the bot list of the AI Inspector (it is out of the field AI). */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_AIInspectorGoalkeeper
{
	GENERATED_BODY()

	/** Goalkeeper character. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	TObjectPtr<APawn> Pawn = nullptr;

	/** Team (0 red, 1 blue). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	int32 TeamIndex = -1;

	/** True when a human plays it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	bool bHuman = false;
};

/**
 * WB Tools > Debug > AI Inspector (devis outils de debug de l'IA): reads the field AI of the Play In Editor world through the runtime API of the
 * devis IA champ (UWB_AIDebugSubsystem). Nothing is computed here. Shared by the Slate panel and the MCP tools.
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_AIInspectorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** World of the running Play In Editor (the first PIE client). None outside PIE. */
	static UWorld* GetPIEWorld();

	/** Debug subsystem of the PIE world, with the AI Debug Style given to it (God View, labels and layers need it). None outside PIE. */
	static UWB_AIDebugSubsystem* GetPIEDebug();

	/** Gives the AI Debug Style and the hidden overhead channels (Editor Preferences) to the PIE world at each Play start, so a preset applied by a gym can draw before the panel opens. */
	static void RegisterPIEHook();

	/** Removes the hook of RegisterPIEHook. */
	static void UnregisterPIEHook();

	/** Bots of the PIE world (field bots, then the goalkeeper bots), with their card. Empty outside PIE. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static TArray<FWB_AIBotCard> GetAIBots();

	/** Goalkeepers of the PIE world (a human goalkeeper is shown read-only in the bot list; a goalkeeper bot is a bot of GetAIBots). */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static TArray<FWB_AIInspectorGoalkeeper> GetGoalkeepers();

	/** Bot of the PIE world (field bot or goalkeeper) named BotName (display name without spaces, e.g. RedLeft, or its actor name). None when not found. */
	static AController* FindBot(const FString& BotName);

	/** Decision snapshot of a bot of the PIE world (priority ladder, active chain, conditions). Empty when not found. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static FWB_AIDecisionSnapshot GetAIBotSnapshot(const FString& BotName);

	/** Decision log of a bot of the PIE world, as Markdown. Empty when not found. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static FString GetAIBotLog(const FString& BotName);

	/** Short text of the session for the toolbar: map, format, play time. */
	static FString GetSessionText();

	// ---- Act (debug-tools devis, lots 3 to 6): the panel and the MCP tools share these. Each returns the common result: Success with what it did, Error with why not. ----

	/** Camera: Ball, Player1 to Player4 (a human of the match), SelectedBot or GodView. Orthographic: 1 / 0 for the God View, -1 keeps it. bResetFraming: God View back to the automatic framing. */
	static FWB_ToolResult SetCamera(const FString& Camera, int32 Orthographic = -1, bool bResetFraming = false);

	/** Selects a bot (camera Selected bot, labels in focus, Bot scope). */
	static FWB_ToolResult SelectBot(const FString& BotName);

	/**
	 * Sets a switch or a coordinator lock. Mode: Auto, Off or Forced. Scope: Bot (BotName, or the selected bot when empty), Team (TeamIndex) or All.
	 * Value: forced measure value, or forced result (draw option, band 1-3, task 1-4, tokens, enemy number of AI.Coord.Target).
	 */
	static FWB_ToolResult SetGate(const FString& Tag, const FString& Mode, const FString& Scope, const FString& BotName, int32 TeamIndex, float Value);

	/** Reset all to Auto: switches, locks, Solo, Mute, pauses. */
	static FWB_ToolResult ResetAll();

	/** Pauses or resumes bots (goalkeepers included). Bots: a bot name, team0, team1 or all. */
	static FWB_ToolResult SetPaused(const FString& Bots, bool bPaused);

	/** Lets paused bots take one decision. Bots: a bot name, team0, team1 or all. */
	static FWB_ToolResult Step(const FString& Bots);

	/** Solo on a bot (every other one muted). Empty BotName: Solo off. */
	static FWB_ToolResult SetSolo(const FString& BotName);

	/** Mutes or unmutes a bot (muted: paused, no decision). */
	static FWB_ToolResult SetMuted(const FString& BotName, bool bMuted);

	/** Turns a 3D layer on or off (EWB_AIDebugLayer name, e.g. ShotLines). ForAllBots: 1 every bot, 0 the selected bot, -1 keeps it. */
	static FWB_ToolResult SetLayer(const FString& Layer, bool bOn, int32 ForAllBots = -1);

	/** World labels: Off, Focus (selected bot) or All. */
	static FWB_ToolResult SetLabels(const FString& Mode);

	/** Hides or shows a channel of the debug texts above the characters (Debug.Overhead.AILabel, Role, Band, Brain, Goalkeeper, State, or all). Kept in Editor Preferences. */
	static FWB_ToolResult SetOverheadChannel(const FString& Channel, bool bHidden);

	/** Pushes the hidden overhead channels of Editor Preferences to the PIE world (Play start). */
	static void ApplyHiddenOverheadChannels();

	/** Provokes a situation (EWB_AIDebugEvent name, e.g. GiveBall) for a bot (empty: the selected one). Point: FreeBallAt only. */
	static FWB_ToolResult TriggerEvent(const FString& Event, const FString& BotName, FVector Point);

	/** Seed of the draws of every bot. */
	static FWB_ToolResult SetSeed(int32 Seed);

	/** Saves the current debug configuration as DA_AIDebugPreset_<Name> in the preset folder of the WB Tools settings (replaced when it exists). */
	static FWB_ToolResult SavePreset(const FString& Name);

	/** Applies a preset of the preset folder, by name (with or without DA_AIDebugPreset_). */
	static FWB_ToolResult ApplyPreset(const FString& Name);

	/** Names of the presets of the preset folder. */
	static TArray<FString> GetPresetNames();

	/** Active debug settings, one line each (toolbar counter). */
	static TArray<FString> GetActiveDebugSettings();

private:
	static AController* ResolveBot(UWB_AIDebugSubsystem* Debug, const FString& BotName);
	static TArray<AController*> ResolveBots(UWB_AIDebugSubsystem* Debug, const FString& Bots);
};

/** Bridge of the AI Inspector panel to the delegates of UWB_AIDebugSubsystem (dynamic delegates need a UObject). */
UCLASS(Transient)
class WRECKINGBALLEDITOR_API UWB_AIInspectorListener : public UObject
{
	GENERATED_BODY()

public:
	/** Called on every change the panel shows (decision, log, pause, switch, bot list). */
	TFunction<void()> OnChanged;

	/** Binds to Debug (unbinds the previous one). */
	void Bind(UWB_AIDebugSubsystem* Debug);

	/** Unbinds from the current subsystem. */
	void Unbind();

	/** Subsystem currently bound. */
	UWB_AIDebugSubsystem* GetBound() const { return Bound.Get(); }

private:
	TWeakObjectPtr<UWB_AIDebugSubsystem> Bound;

	UFUNCTION()
	void HandleDecision(AController* Bot);

	UFUNCTION()
	void HandleLog(AController* Bot, const FWB_AILogEntry& Entry);

	UFUNCTION()
	void HandlePause(AController* Bot, bool bPaused);

	UFUNCTION()
	void HandleGate(FGameplayTag Tag);

	UFUNCTION()
	void HandleBots();

	UFUNCTION()
	void HandleSelection(AController* Bot);

	UFUNCTION()
	void HandleDisplay();
};

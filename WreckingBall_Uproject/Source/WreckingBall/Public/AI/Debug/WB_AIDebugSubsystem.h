#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "AI/FieldPlayer/WB_FieldPlayerTypes.h"
#include "AI/FieldPlayer/WB_FieldAIMeasureLibrary.h"
#include "WB_AIDebugSubsystem.generated.h"

class AController;
class AActor;
class APlayerController;
class AWB_AIGodViewCamera;
class AWB_SoccerAIController_Base;
class UBehaviorTree;
class UBTNode;
class UWB_AIDebugPreset;
class UWB_AIDebugStyleProfile;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnAIDecisionChanged, AController*, Bot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnAIGateChanged, FGameplayTag, Tag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnAIBotPauseChanged, AController*, Bot, bool, bPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnAILogEntryAdded, AController*, Bot, const FWB_AILogEntry&, Entry);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnAIBotsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnAISelectionChanged, AController*, Bot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnAIDisplayChanged);

/**
 * Debug anchor points of the field player AI (devis IA champ, rule 8 and lots 1, 3, 10): the switches Auto / Off / Forced and their scope,
 * the seed of the draws, the pause and step of a bot, the decision snapshot, the last measures and draws, and the decision log.
 * Debug-tools devis, lots 3 to 6: the selected bot, the cameras (Selected bot, God View), the world labels, Solo / Mute, the count of active
 * debug settings, the 3D layers, the provoked situations and the presets.
 * Goalkeeper bots (intent brain) are shown too: selection, cameras, labels, pause, step, Solo / Mute, layers and their intent ladder (no switch yet).
 * Read and drive it from Blueprint, the WB Tools AI Inspector, the MCP tools or the console commands WB.AI.*.
 * Cost: nothing is computed when no tool reads it; with every switch on Auto, a gate check is one test on an empty list. It ticks only while labels,
 * a 3D layer or the God View are on. In Shipping every switch is Auto.
 */
UCLASS()
class WRECKINGBALL_API UWB_AIDebugSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual void Deinitialize() override;

	/** The subsystem of the world of WorldContextObject. None outside a game world. */
	UFUNCTION(BlueprintPure, Category = "AIDebug", meta = (WorldContext = "WorldContextObject"))
	static UWB_AIDebugSubsystem* GetAIDebug(const UObject* WorldContextObject);

	// ---- Switches ----

	/**
	 * Sets a switch. Mode Auto removes the override of this tag and scope.
	 * @param Tag AI.Branch.*, AI.Measure.*, AI.Draw.*, AI.Coord.* or AI.Keeper.* (goalkeeper brain).
	 * @param Scope All bots, one team (TeamIndex) or one bot (Bot).
	 * @param ForcedValue Value of a Forced measure.
	 * @param ForcedResult Result of a Forced draw or coordinator decision (see the comment of the tag).
	 */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Switches")
	void SetGate(FGameplayTag Tag, EWB_AIGateMode Mode, EWB_AIGateScope Scope, AController* Bot, int32 TeamIndex, float ForcedValue, int32 ForcedResult);

	/** Puts every switch back on Auto. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Switches")
	void ResetAllGates();

	/** Every switch that is not on Auto. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Switches")
	TArray<FWB_AIGateOverride> GetGateOverrides() const { return Overrides; }

	/** Position of the switch of Tag for Bot (most precise scope; Off on a parent tag cuts the children). */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Switches")
	EWB_AIGateMode GetGateMode(FGameplayTag Tag, const AController* Bot, float& OutForcedValue, int32& OutForcedResult) const;

	/** C++ fast path of GetGateMode: Auto at once while no switch is set. Out values may be null. */
	EWB_AIGateMode QueryGate(const FGameplayTag& Tag, const AController* Bot, float* OutForcedValue = nullptr, int32* OutForcedResult = nullptr) const;

	// ---- Draws ----

	/**
	 * Weighted draw of the field AI (rule 4), from the random stream of Bot (global seed). Off: first option. Forced: ForcedResult.
	 * Keeps the result (GetBotLastDraw) and writes it to the log. Returns the index of the chosen option.
	 */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Draws")
	int32 DrawWeighted(AController* Bot, FGameplayTag Tag, const TArray<FString>& Options, const TArray<float>& Weights);

	/** Random value between Min and Max from the stream of Bot (charge of a throw, aim errors). Same seed, same values. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Draws")
	float RandomRange(AController* Bot, float Min, float Max);

	/** Global seed of the draws: every bot stream starts again from it (same seed, same sequence). */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Draws")
	void SetSeed(int32 NewSeed);

	/** Current global seed. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Draws")
	int32 GetSeed() const { return Seed; }

	// ---- Measures ----

	/** Keeps the last value of a measure of Bot (lot 3). Called by the coordinator after the switch is applied. */
	void RecordMeasure(const AController* Bot, const FGameplayTag& Tag, float Value, EWB_AIGateMode Mode, EWB_AIEvalTrigger Trigger);

	/**
	 * Measure through its switch: Off returns NeutralValue, Forced the imposed value, Auto runs Compute. The result is kept for Bot.
	 */
	float GatedMeasure(const AController* Bot, const FGameplayTag& Tag, float NeutralValue, EWB_AIEvalTrigger Trigger, TFunctionRef<float()> Compute);

	// ---- Field bots ----

	/** Adds a field bot (its BT_FieldPlayer started). BehaviorTree gives the branches of the root to the snapshot. */
	void RegisterFieldBot(AWB_SoccerAIController_Base* Bot, const UBehaviorTree* BehaviorTree);

	/** Removes a field bot (unpossess, end of play). */
	void UnregisterFieldBot(AController* Bot);

	/** Field bots of TeamIndex (-1: every team), in team then place order. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Bots")
	TArray<AController*> GetFieldBots(int32 TeamIndex = -1) const;

	/** Bots shown by the tools: the field bots, then the goalkeeper bot of each team (intent brain), in team order. TeamIndex -1: every team. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Bots")
	TArray<AController*> GetDebugBots(int32 TeamIndex = -1) const;

	/** True for a goalkeeper bot (role Goalkeeper, intent brain, no Behavior Tree). */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Bots")
	bool IsGoalkeeperBot(const AController* Bot) const;

	/**
	 * A goalkeeper bot reports its decision of this frame (called by its brain): first call adds it to the tools; the snapshot (its intent ladder)
	 * and the log change only when the intent or the task changes; a step of the debug pause ends here.
	 */
	void ReportGoalkeeper(AWB_SoccerAIController_Base* Bot);

	/** Character of human player PlayerNumber (1 to 4), None when that player does not play (no local player, or no character of a team). */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Camera")
	APawn* GetHumanPlayerPawn(int32 PlayerNumber) const;

	/** Short name of a bot for the tools, e.g. "Red Left". */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Bots")
	FString GetBotDisplayName(const AController* Bot) const;

	/** Finds a field bot from a console argument: its display name without spaces (RedLeft), its actor name, or the name of its pawn (ignoring case). */
	AController* FindBotByName(const FString& Name) const;

	// ---- Snapshot (written by the BT nodes) ----

	/** A debug gate decorator evaluated its branch for Bot. RootIndex: index among the root branches, -1 deeper. */
	void ReportBranch(AController* Bot, const FWB_AIBranchState& State, int32 RootIndex);

	/** A task of the field AI starts for Bot: builds the active chain from the node up to the root, then broadcasts OnDecisionChanged if it changed. */
	void ReportActiveTask(AController* Bot, const UBTNode* TaskNode);

	/** What triggered the next evaluation of Bot (written by the coordinator with the Blackboard keys). */
	void SetEvalTrigger(const AController* Bot, EWB_AIEvalTrigger Trigger);

	/** Decision snapshot of Bot. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Read")
	FWB_AIDecisionSnapshot GetBotSnapshot(const AController* Bot) const;

	/** Last value of every measure of Bot. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Read")
	TArray<FWB_AIMeasureRecord> GetBotMeasures(const AController* Bot) const;

	/** Last draw of Bot. False when it has none. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Read")
	bool GetBotLastDraw(const AController* Bot, FWB_AIDrawRecord& OutDraw) const;

	/** Identity and state of Bot (band, task, mode, zone, target, energy, tokens, pause). */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Read")
	FWB_AIBotCard GetBotCard(AController* Bot) const;

	/** Destruction tokens and unbreakable walls of a team. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Read")
	FWB_AITeamInfo GetTeamInfo(int32 TeamIndex) const;

	// ---- Log ----

	/** Adds an entry (English text) to the log of Bot (ring buffer of DecisionLogSize entries). */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Log")
	void AddLogEntry(AController* Bot, EWB_AILogKind Kind, const FString& Text);

	/** Log of Bot, oldest first. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Log")
	TArray<FWB_AILogEntry> GetBotLog(const AController* Bot) const;

	/** Log of Bot as a Markdown table (Copy as Markdown of the tools). */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Log")
	FString ExportBotLogMarkdown(const AController* Bot) const;

	// ---- Pause and step ----

	/** Pauses or resumes Bot: paused, it stops at once and stands idle, keeps the ball and its object; resumed, it evaluates again from the root. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Pause")
	void SetBotPaused(AController* Bot, bool bPaused);

	/** Pauses or resumes every field bot of TeamIndex (-1: all). */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Pause")
	void SetAllBotsPaused(bool bPaused, int32 TeamIndex = -1);

	/** Paused bot: lets it take exactly one decision, then it is paused again. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Pause")
	void StepBot(AController* Bot);

	/** True while Bot is paused by the debug. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Pause")
	bool IsBotPaused(const AController* Bot) const;

	// ---- Provoked situations (debug-tools devis, lot 6; advanced for IA champ lot 5) ----

	/**
	 * Gives Bot an object through the real grab command: the nearest free object of SizeRank (-1: any Small to XLarge) is set in front of it, then the
	 * bot grabs it (new tries for a second). Writes ThrowContext, so BT_Lancer picks the matching branch. Returns the object, None when none was found.
	 */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Provoke")
	AActor* GiveObjectToBot(AController* Bot, EWB_ThrowContext Context, int32 SizeRank = -1);

	// ---- Style (colors and sizes of the God View, labels and layers) ----

	/** Visual charter of the debug tools (DA_AIDebugStyle_Default), given by the WB Tools at each PIE. The God View, labels and layers need it. */
	void SetStyle(const UWB_AIDebugStyleProfile* InStyle);

	/** Visual charter given by SetStyle. None until the editor tools give it. */
	const UWB_AIDebugStyleProfile* GetStyle() const { return Style.Get(); }

	// ---- Selection (debug-tools devis, lot 3) ----

	/** Selects a bot for the tools: camera Selected bot, labels in focus, layers of the selected bot, Bot scope of the panel. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Selection")
	void SetSelectedBot(AController* Bot);

	/** Selected bot. None when none is selected or it left. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Selection")
	AController* GetSelectedBot() const { return SelectedBot.Get(); }

	// ---- Cameras (lot 3) ----

	/**
	 * Camera of the tools. Ball / Player1 / SelectedBot: the shared match camera (UWB_CameraModeComponent). GodView: a top view framed on the Field Layout,
	 * mouse freed (wheel: zoom, right drag: pan, left click: select a bot). Returns false when it cannot (no camera mode component, no style, no Field Layout).
	 */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Camera")
	bool SetDebugCamera(EWB_AIDebugCamera Camera);

	/** Current camera of the tools. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Camera")
	EWB_AIDebugCamera GetDebugCamera() const { return DebugCamera; }

	/** God View: orthographic (true) or perspective. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Camera")
	void SetGodViewOrthographic(bool bOrthographic);

	/** True when the God View is orthographic. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Camera")
	bool IsGodViewOrthographic() const;

	/** God View: back to the automatic framing on the Field Layout. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Camera")
	void ResetGodViewFraming();

	// ---- World labels (lot 3) ----

	/** Labels above the bots: name and active branch, for the selected bot or every field bot. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Labels")
	void SetLabelMode(EWB_AILabelMode Mode);

	/** Current labels. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Labels")
	EWB_AILabelMode GetLabelMode() const { return LabelMode; }

	// ---- Solo / Mute (lot 4) ----

	/** Mutes or unmutes Bot: muted, it is paused (it stays, takes no decision). */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Mixing")
	void SetBotMuted(AController* Bot, bool bMuted);

	/** True while Bot is muted. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Mixing")
	bool IsBotMuted(const AController* Bot) const;

	/** Solo on Bot: every other field bot is muted. None: Solo off, every muted bot plays again. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Mixing")
	void SetSolo(AController* Bot);

	/** Solo bot. None when Solo is off. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Mixing")
	AController* GetSoloBot() const { return SoloBot.Get(); }

	// ---- Active debug settings (lot 4) ----

	/** Every debug setting that changes the behavior of the bots (switches, locks, Solo, Mute, pauses), one line each, for the toolbar counter. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Switches")
	TArray<FString> GetActiveDebugSettings() const;

	/** Reset all to Auto: every switch and lock on Auto, Solo and Mute off, every bot resumed. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Switches")
	void ResetAllDebugSettings();

	/** Enemies a Forced AI.Coord.Target of Bot can choose: ForcedResult N is the Nth of this list (1 first). */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Switches")
	TArray<APawn*> GetTargetOptions(AController* Bot) const;

	/** Last draw of Tag for Bot (its options and result). False when Bot never drew it. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Read")
	bool GetBotDraw(const AController* Bot, FGameplayTag Tag, FWB_AIDrawRecord& OutDraw) const;

	// ---- 3D layers (lot 5) ----

	/** Turns a 3D layer on or off. Nothing is kept nor drawn while it is off. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Layers")
	void SetLayer(EWB_AIDebugLayer Layer, bool bOn);

	/** True when Layer is on. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Layers")
	bool IsLayerOn(EWB_AIDebugLayer Layer) const;

	/** The layers show every field bot (true) or only the selected bot. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Layers")
	void SetLayersForAllBots(bool bAllBots);

	/** True when the layers show every field bot. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Layers")
	bool AreLayersForAllBots() const { return bLayersForAllBots; }

	/** True when the measures of Bot should hand their geometry for Layer (the layer is on and Bot is shown). One test: free when the layers are off. */
	bool WantsGeometry(EWB_AIDebugLayer Layer, const AController* Bot) const;

	/** Geometry of a measure of Bot for Layer (the rays of the measure, as measured). Replaces the previous one, or adds to it when bAppend. */
	void RecordGeometry(const AController* Bot, EWB_AIDebugLayer Layer, const TArray<FWB_AIRay>& Rays, bool bAppend = false);

	/** What Layer draws now for Bot (lines, marks). 0: the layer has nothing to draw for this bot (no data: the bot is not in the situation). */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Layers")
	int32 GetLayerItemCount(AController* Bot, EWB_AIDebugLayer Layer) const;

	// ---- Provoked situations (lot 6) ----

	/**
	 * Provokes a situation through the same path as the real event (see EWB_AIDebugEvent). Bot: the bot concerned (the selected one from the tools).
	 * Point: FreeBallAt only. Returns false when it could not (OutMessage says why, also written in the log of the bot).
	 */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Provoke")
	bool TriggerEvent(EWB_AIDebugEvent Event, AController* Bot, FVector Point, FString& OutMessage);

	/** Free ball at a point: the next left click in the God View drops the ball there. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Provoke")
	void ArmFreeBallClick();

	/** True while the God View waits for the click of Free ball at a point. */
	UFUNCTION(BlueprintPure, Category = "AIDebug|Provoke")
	bool IsFreeBallClickArmed() const { return bFreeBallClickArmed; }

	// ---- Presets (lot 6) ----

	/** Writes the current configuration (switches, locks, Solo / Mute, seed, layers, labels) into Preset. The caller saves the asset. */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Presets")
	void CaptureToPreset(UWB_AIDebugPreset* Preset) const;

	/**
	 * Applies Preset: every current debug setting back to Auto first, then its switches, locks, Solo / Mute, seed, layers and labels.
	 * A bot named by the preset and not started yet gets its entries when it starts.
	 */
	UFUNCTION(BlueprintCallable, Category = "AIDebug|Presets")
	void ApplyPreset(const UWB_AIDebugPreset* Preset);

	// ---- Events for the tools ----

	/** The active chain of a bot changed. */
	UPROPERTY(BlueprintAssignable, Category = "AIDebug")
	FWB_OnAIDecisionChanged OnDecisionChanged;

	/** A switch changed (Auto, Off, Forced). Tag is empty after ResetAllGates. */
	UPROPERTY(BlueprintAssignable, Category = "AIDebug")
	FWB_OnAIGateChanged OnGateChanged;

	/** A bot was paused or resumed. */
	UPROPERTY(BlueprintAssignable, Category = "AIDebug")
	FWB_OnAIBotPauseChanged OnBotPauseChanged;

	/** An entry was added to the log of a bot. */
	UPROPERTY(BlueprintAssignable, Category = "AIDebug")
	FWB_OnAILogEntryAdded OnLogEntryAdded;

	/** A field bot was added or removed. */
	UPROPERTY(BlueprintAssignable, Category = "AIDebug")
	FWB_OnAIBotsChanged OnBotsChanged;

	/** The selected bot changed. */
	UPROPERTY(BlueprintAssignable, Category = "AIDebug")
	FWB_OnAISelectionChanged OnSelectionChanged;

	/** Camera, labels, layers, Solo / Mute or seed changed. */
	UPROPERTY(BlueprintAssignable, Category = "AIDebug")
	FWB_OnAIDisplayChanged OnDisplayChanged;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FBotData
	{
		FWB_AIDecisionSnapshot Snapshot;
		TMap<FGameplayTag, FWB_AIBranchState> DeepBranches;
		TWeakObjectPtr<const UBehaviorTree> MainTree;
		TArray<FWB_AILogEntry> Log;
		TMap<FGameplayTag, FWB_AIMeasureRecord> Measures;
		TMap<FGameplayTag, FWB_AIDrawRecord> Draws;
		FGameplayTag LastDrawTag;
		FRandomStream Stream;
		EWB_AIEvalTrigger PendingTrigger = EWB_AIEvalTrigger::None;
		TMap<EWB_AIDebugLayer, TArray<FWB_AIRay>> Geometry;
		bool bPaused = false;
		bool bMuted = false;
		bool bStepPending = false;
		int32 StableId = 0;
		/** Goalkeeper bot (ReportGoalkeeper): its active root branch and task at the last report. */
		bool bGoalkeeper = false;
		int32 GoalkeeperRoot = INDEX_NONE;
		FString GoalkeeperTask;
	};

	FBotData* FindData(const AController* Bot);
	const FBotData* FindData(const AController* Bot) const;
	FBotData& FindOrAddData(const AController* Bot);
	void SeedStream(FBotData& Data) const;
	int32 GetLogSize(const AController* Bot) const;
	bool MatchesScope(const FWB_AIGateOverride& Override, const AController* Bot, int32 BotTeam) const;
	void NotifyGateChanged(const FGameplayTag& Tag);
	void UpdateTickNeeded();
	bool CheckStyle(const TCHAR* Feature) const;
	APlayerController* GetFirstPlayerController() const;
	void LeaveGodView();
	void TickGodViewInput();
	void DrawLabels() const;
	void DrawLayers() const;
	/** Look of Layer in the style; warns once and returns null when the style has no entry for it (the layer is then not drawn). */
	const FWB_AIDebugLayerStyle* FindLayerStyle(EWB_AIDebugLayer Layer) const;
	void BuildGoalkeeperSnapshot(AWB_SoccerAIController_Base* Bot, FBotData& Data, int32 Root) const;
	void PauseAfterStep(AController* Bot, FBotData& Data);
	void ApplyPendingPresetTo(AController* Bot);
	AActor* GetMatchBall() const;
	void ReleaseBall(AActor* Ball) const;

	UPROPERTY(Transient)
	TArray<FWB_AIGateOverride> Overrides;

	UPROPERTY(Transient)
	TObjectPtr<UWB_AIDebugStyleProfile> Style;

	UPROPERTY(Transient)
	TObjectPtr<AWB_AIGodViewCamera> GodView;

	UPROPERTY(Transient)
	TObjectPtr<AActor> ViewTargetBeforeGodView;

	/** Entries of the applied preset for bots that were not started yet (Bot scope switches, Mute, Solo). */
	TArray<FWB_AIDebugPresetGate> PendingBotGates;
	TArray<FString> PendingMutedBots;
	FString PendingSoloBot;

	TMap<TWeakObjectPtr<AController>, FBotData> Bots;
	TWeakObjectPtr<AController> SelectedBot;
	TWeakObjectPtr<AController> SoloBot;
	EWB_AIDebugCamera DebugCamera = EWB_AIDebugCamera::Ball;
	EWB_AILabelMode LabelMode = EWB_AILabelMode::Off;
	uint32 LayerMask = 0;
	bool bLayersForAllBots = false;
	bool bTickNeeded = false;
	bool bFreeBallClickArmed = false;
	bool bShowCursorBeforeGodView = false;
	FVector2D LastMousePosition = FVector2D::ZeroVector;
	bool bPanning = false;
	mutable bool bWarnedNoStyle = false;
	mutable TSet<EWB_AIDebugLayer> WarnedLayerStyles;

	/** The missing profile of the decision log was already reported. */
	mutable bool bWarnedNoLogProfile = false;
	int32 Seed = 0;
};

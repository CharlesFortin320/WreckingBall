#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "AI/FieldPlayer/WB_FieldPlayerTypes.h"
#include "WB_AIDebugSubsystem.generated.h"

class AController;
class AWB_SoccerAIController_Base;
class UBehaviorTree;
class UBTNode;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnAIDecisionChanged, AController*, Bot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnAIGateChanged, FGameplayTag, Tag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnAIBotPauseChanged, AController*, Bot, bool, bPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnAILogEntryAdded, AController*, Bot, const FWB_AILogEntry&, Entry);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnAIBotsChanged);

/**
 * Debug anchor points of the field player AI (devis IA champ, rule 8 and lots 1, 3, 10): the switches Auto / Off / Forced and their scope,
 * the seed of the draws, the pause and step of a bot, the decision snapshot, the last measures and draws, and the decision log.
 * Read and drive it from Blueprint, the WB Tools AI Inspector, the MCP tools or the console commands WB.AI.*.
 * Cost: nothing is computed when no tool reads it; with every switch on Auto, a gate check is one test on an empty list. In Shipping every switch is Auto.
 */
UCLASS()
class WRECKINGBALL_API UWB_AIDebugSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The subsystem of the world of WorldContextObject. None outside a game world. */
	UFUNCTION(BlueprintPure, Category = "AIDebug", meta = (WorldContext = "WorldContextObject"))
	static UWB_AIDebugSubsystem* GetAIDebug(const UObject* WorldContextObject);

	// ---- Switches ----

	/**
	 * Sets a switch. Mode Auto removes the override of this tag and scope.
	 * @param Tag AI.Branch.*, AI.Measure.*, AI.Draw.* or AI.Coord.*.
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
		bool bPaused = false;
		bool bStepPending = false;
		int32 StableId = 0;
	};

	FBotData* FindData(const AController* Bot);
	const FBotData* FindData(const AController* Bot) const;
	FBotData& FindOrAddData(const AController* Bot);
	void SeedStream(FBotData& Data) const;
	int32 GetLogSize(const AController* Bot) const;
	bool MatchesScope(const FWB_AIGateOverride& Override, const AController* Bot, int32 BotTeam) const;
	void NotifyGateChanged(const FGameplayTag& Tag);

	UPROPERTY(Transient)
	TArray<FWB_AIGateOverride> Overrides;

	TMap<TWeakObjectPtr<AController>, FBotData> Bots;
	int32 Seed = 0;
};

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Match/FieldLayout/WB_FieldLayoutTypes.h"
#include "WB_AIDebugTypes.generated.h"

class AController;

/** Position of a debug switch (devis IA champ, rule 8): on a branch, a measure, a draw or a coordinator decision. */
UENUM(BlueprintType)
enum class EWB_AIGateMode : uint8
{
	/** Normal behavior. */
	Auto UMETA(DisplayName = "Auto"),
	/** Branch skipped, measure neutral, draw ignored (first choice), decision no longer computed (the last result stays). */
	Off UMETA(DisplayName = "Off"),
	/** Branch chosen (when it can run), value or result imposed. */
	Forced UMETA(DisplayName = "Forced")
};

/** Reach of a debug switch. The most precise scope wins: Bot, then Team, then All. */
UENUM(BlueprintType)
enum class EWB_AIGateScope : uint8
{
	/** Every field bot. */
	All UMETA(DisplayName = "All bots"),
	/** The field bots of one team. */
	Team UMETA(DisplayName = "Team"),
	/** One bot. */
	Bot UMETA(DisplayName = "Bot")
};

/** Camera chosen in the AI Inspector (debug-tools devis, lot 3). */
UENUM(BlueprintType)
enum class EWB_AIDebugCamera : uint8
{
	/** Match camera: the ball and its carrier. */
	Ball UMETA(DisplayName = "Ball"),
	/** Shared camera on the character of Player 1. */
	Player1 UMETA(DisplayName = "Player 1"),
	/** Shared camera on the selected bot (follows the selection). */
	SelectedBot UMETA(DisplayName = "Selected bot"),
	/** Top view framed on the Field Layout; mouse wheel zooms, right drag pans, left click selects a bot. */
	GodView UMETA(DisplayName = "God View"),
	/** Shared camera on the character of Player 2 (shown only when that player plays). */
	Player2 UMETA(DisplayName = "Player 2"),
	/** Shared camera on the character of Player 3 (shown only when that player plays). */
	Player3 UMETA(DisplayName = "Player 3"),
	/** Shared camera on the character of Player 4 (shown only when that player plays). */
	Player4 UMETA(DisplayName = "Player 4")
};

/** World labels of the bots (name and active branch above the characters). */
UENUM(BlueprintType)
enum class EWB_AILabelMode : uint8
{
	/** No label. */
	Off UMETA(DisplayName = "Off"),
	/** Only the selected bot. */
	Focus UMETA(DisplayName = "Selected bot"),
	/** Every field bot. */
	All UMETA(DisplayName = "All bots")
};

/** 3D layer of the debug tools (debug-tools devis, lot 5). Nothing is drawn nor kept while a layer is off. */
UENUM(BlueprintType)
enum class EWB_AIDebugLayer : uint8
{
	/** Bands and zones of the Field Layout (WB.FieldLayout.Debug). */
	FieldLayout UMETA(DisplayName = "Bands and zones"),
	/** Ray grids of both goals (goal coverage measures). */
	GoalGrid UMETA(DisplayName = "Goal ray grid"),
	/** Shot lines of the carrier (free / blocked). */
	ShotLines UMETA(DisplayName = "Shot lines"),
	/** Wall ahead fan of the carrier. */
	WallFan UMETA(DisplayName = "Wall ahead fan"),
	/** NavMesh path compared with the straight way through the wall (defense chase). */
	PathVsWall UMETA(DisplayName = "Path vs wall"),
	/** Pass line of the carrier to its available ally. */
	PassLine UMETA(DisplayName = "Pass line"),
	/** Marking target of the bot. */
	MarkTarget UMETA(DisplayName = "Marking target"),
	/** Walls the team remembers as unbreakable. */
	UnbreakableWalls UMETA(DisplayName = "Unbreakable walls"),
	/** Holders of the destruction tokens. */
	Tokens UMETA(DisplayName = "Destruction tokens"),
	/** Where the bot goes: the path it follows and the point it heads to. */
	Destination UMETA(DisplayName = "Destination"),
	/** What the bot sees: its facing, its sight cone and a line to each character or ball it perceives. */
	Perception UMETA(DisplayName = "Perception")
};

/** Last 3D layer of EWB_AIDebugLayer (loops over the layers). */
constexpr EWB_AIDebugLayer WB_LastAIDebugLayer = EWB_AIDebugLayer::Perception;

/** Look of one 3D layer (AI Debug Style, LayerStyles): colors, height above the measured lines and thickness, so two layers never draw on top of each other. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIDebugLayerStyle
{
	GENERATED_BODY()

	/** Free ray or line (not blocked), path, sight line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FLinearColor Clear = FLinearColor::Green;

	/** Blocked ray or line; second color of the layer (wall way, goal point, facing). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FLinearColor Blocked = FLinearColor::Red;

	/** Height added to the drawing, in cm: lifts this layer above the others measured at the same height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AIDebug", meta = (Units = "Centimeters"))
	float HeightOffset = 0.f;

	/** Thickness of the lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AIDebug", meta = (ClampMin = "0"))
	float Thickness = 2.f;

	/** Size of the marks of the layer, in cm (circle under a target, end point, facing arrow). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AIDebug", meta = (ClampMin = "0", Units = "Centimeters"))
	float MarkSize = 40.f;
};

/** Situation provoked from the debug tools (debug-tools devis, lot 6), through the same path as the real event. */
UENUM(BlueprintType)
enum class EWB_AIDebugEvent : uint8
{
	/** The ball is set at the feet of the bot, at rest: it catches it by walking. */
	GiveBall UMETA(DisplayName = "Give the ball"),
	/** The ball is freed and dropped at a point (click in the God View, or the point given). */
	FreeBallAt UMETA(DisplayName = "Free ball at a point"),
	/** The carrier of the team passes to the bot (real pass command). */
	PassToBot UMETA(DisplayName = "Pass signal to the bot"),
	/** GO of the kickoff (NotifyKickoffGo). */
	Go UMETA(DisplayName = "GO"),
	/** The bot is hit by an object thrown by the nearest enemy (real thrown hit). */
	Stun UMETA(DisplayName = "Stunned"),
	/** Energy of the bot emptied. */
	EnergyEmpty UMETA(DisplayName = "Energy empty"),
	/** Energy of the bot refilled. */
	EnergyFull UMETA(DisplayName = "Energy full"),
	/** The wall in front of the bot is remembered as unbreakable by its team. */
	WallUnbreakable UMETA(DisplayName = "Wall declared unbreakable")
};

/** State of a branch in the decision snapshot of a bot. */
UENUM(BlueprintType)
enum class EWB_AIBranchStatus : uint8
{
	/** Not evaluated at the last decision (a branch before it won). */
	NotEvaluated UMETA(DisplayName = "Not evaluated"),
	/** The branch runs (or one of its children). */
	Active UMETA(DisplayName = "Active"),
	/** A condition of the branch is false. */
	ConditionFalse UMETA(DisplayName = "Condition false"),
	/** Switched Off by the debug. */
	Cut UMETA(DisplayName = "Cut (debug)")
};

/** What triggered the last evaluation of a bot. */
UENUM(BlueprintType)
enum class EWB_AIEvalTrigger : uint8
{
	/** Nothing yet. */
	None UMETA(DisplayName = "None"),
	/** A game event (possession, pass, zone change, GO...). */
	Event UMETA(DisplayName = "Event"),
	/** The light timer of the coordinator (~0.5 s). */
	LightTimer UMETA(DisplayName = "Light timer"),
	/** The slow timer of the coordinator (~2 to 3 s). */
	SlowTimer UMETA(DisplayName = "Slow timer"),
	/** A debug action (switch, pause, step). */
	Debug UMETA(DisplayName = "Debug")
};

/** Type of an entry of the decision log. */
UENUM(BlueprintType)
enum class EWB_AILogKind : uint8
{
	/** The active branch changed. */
	Branch UMETA(DisplayName = "Branch"),
	/** A coordinator decision: band, task, target, token. */
	Role UMETA(DisplayName = "Role"),
	/** A weighted draw. */
	Draw UMETA(DisplayName = "Draw"),
	/** A debug setting or action. */
	Debug UMETA(DisplayName = "Debug")
};

/** One condition of a branch, as the decorator describes it (text in English). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIConditionReport
{
	GENERATED_BODY()

	/** What is tested, e.g. "TeamHasBall == false". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString Label;

	/** Value read at the evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString ReadValue;

	/** Value expected. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString ExpectedValue;

	/** True when the condition holds. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	bool bPassed = false;
};

/** One branch of the Behavior Tree in the decision snapshot of a bot. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIBranchState
{
	GENERATED_BODY()

	/** Tag of the branch (AI.Branch.*). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FGameplayTag Tag;

	/** Name of the branch in English. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString Label;

	/** State at the last evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_AIBranchStatus Status = EWB_AIBranchStatus::NotEvaluated;

	/** Reason in one line (English): the first condition that fails, the debug cut, or why the branch runs. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString Reason;

	/** Every condition of the branch at the last evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TArray<FWB_AIConditionReport> Conditions;

	/** Depth in the tree: 0 = a branch of the root. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	int32 Depth = 0;

	/** Position of the switch of the branch for this bot at the last evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_AIGateMode GateMode = EWB_AIGateMode::Auto;

	/** World time of the last evaluation of the branch. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	double EvalTime = 0.0;
};

/** Decision of one bot, updated only when it changes or is evaluated again (devis IA champ, lot 1). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIDecisionSnapshot
{
	GENERATED_BODY()

	/** Active chain in one line, e.g. "Defensive > Sentinel > Build". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString ActiveChain;

	/** Final task of the active chain (its node name). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString ActiveTask;

	/** The branches of the root, in the order of the tree, with their state and reason. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TArray<FWB_AIBranchState> RootBranches;

	/** The active branch unfolded down to the final decision (depth 1 and more). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TArray<FWB_AIBranchState> ActivePath;

	/** What triggered the last evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_AIEvalTrigger Trigger = EWB_AIEvalTrigger::None;

	/** World time of the last evaluation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	double EvalTime = 0.0;
};

/** Last value of a measure for one bot (devis IA champ, lot 3). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIMeasureRecord
{
	GENERATED_BODY()

	/** Tag of the measure (AI.Measure.*). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FGameplayTag Tag;

	/** Value (ratio, distance in cm or count). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	float Value = 0.f;

	/** Position of the switch when it was measured (Off: neutral value, Forced: imposed value). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_AIGateMode GateMode = EWB_AIGateMode::Auto;

	/** What triggered the measure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_AIEvalTrigger Trigger = EWB_AIEvalTrigger::None;

	/** World time of the measure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	double Time = 0.0;
};

/** Last result of a weighted draw for one bot (devis IA champ, lot 3). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIDrawRecord
{
	GENERATED_BODY()

	/** Tag of the draw (AI.Draw.*). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FGameplayTag Tag;

	/** Names of the choices, in English. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TArray<FString> Options;

	/** Weights of the choices, as used. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TArray<float> Weights;

	/** Random value drawn (0..1). -1 when the switch decided (Off or Forced). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	float Rolled = -1.f;

	/** Index of the chosen option. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	int32 ResultIndex = 0;

	/** Position of the switch when it was drawn. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_AIGateMode GateMode = EWB_AIGateMode::Auto;

	/** World time of the draw. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	double Time = 0.0;
};

/** One entry of the decision log of a bot (text in English). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AILogEntry
{
	GENERATED_BODY()

	/** World time. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	double Time = 0.0;

	/** Type of the entry. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_AILogKind Kind = EWB_AILogKind::Branch;

	/** What happened and why, in one line. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString Text;
};

/** One switch set by the debug (devis IA champ, rule 8). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIGateOverride
{
	GENERATED_BODY()

	/** Branch, measure, draw or coordinator decision (AI.Branch.*, AI.Measure.*, AI.Draw.*, AI.Coord.*, AI.Keeper.*). Off on a parent tag cuts its children. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	FGameplayTag Tag;

	/** Position of the switch (Auto removes the override). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	EWB_AIGateMode Mode = EWB_AIGateMode::Auto;

	/** Reach of the switch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	EWB_AIGateScope Scope = EWB_AIGateScope::All;

	/** Team of a Team scope. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	int32 TeamIndex = -1;

	/** Bot of a Bot scope. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	TObjectPtr<AController> Bot = nullptr;

	/** Forced measure: the imposed value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	float ForcedValue = 0.f;

	/** Forced draw or coordinator decision: the imposed result (option index, band 1 Upper / 2 Center / 3 Lower, task, token count). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	int32 ForcedResult = 0;
};

/** One switch kept in a debug preset (UWB_AIDebugPreset): a bot is named, never referenced (bots are spawned again at each Play). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIDebugPresetGate
{
	GENERATED_BODY()

	/** Branch, measure, draw or coordinator decision (AI.Branch.*, AI.Measure.*, AI.Draw.*, AI.Coord.*, AI.Keeper.*). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug", meta = (Categories = "AI"))
	FGameplayTag Tag;

	/** Position of the switch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	EWB_AIGateMode Mode = EWB_AIGateMode::Off;

	/** Reach of the switch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	EWB_AIGateScope Scope = EWB_AIGateScope::All;

	/** Team of a Team scope. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	int32 TeamIndex = -1;

	/** Bot of a Bot scope: its display name without spaces (e.g. RedLeft). Applied when that bot starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	FString BotName;

	/** Forced measure: the imposed value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	float ForcedValue = 0.f;

	/** Forced draw or coordinator decision: the imposed result (see the comment of the tag). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AIDebug")
	int32 ForcedResult = 0;
};

/** Identity and state of a field bot, as shown by the debug tools (devis IA champ, lot 10). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIBotCard
{
	GENERATED_BODY()

	/** The bot. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TObjectPtr<AController> Bot = nullptr;

	/** Its character. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TObjectPtr<APawn> Pawn = nullptr;

	/** Short name for the tools, e.g. "Red Upper". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString DisplayName;

	/** Team (0 red, 1 blue). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	int32 TeamIndex = -1;

	/** Band given by the coordinator (the band it goes to). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_FieldBand Band = EWB_FieldBand::None;

	/** Task in English: Scout, Support, Sentinel, Blocker, Carrier, or none. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString Task;

	/** Mode in English: Offensive or Defensive. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString Mode;

	/** Zone of the bot (neutral keeps the mode). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	EWB_FieldZone Zone = EWB_FieldZone::Neutral;

	/** Marking target (the enemy of its band). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TObjectPtr<APawn> Target = nullptr;

	/** Distance to the target in cm (0 without target). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	float TargetDistance = 0.f;

	/** Energy (0..1). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	float Energy = 0.f;

	/** False while the energy recharges from empty (no sprint before 100 %). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	bool bSprintAllowed = true;

	/** Why it holds an object (BT_Lancer), in English. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	FString ThrowContext;

	/** Destruction tokens used by its team. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	int32 TeamTokensUsed = 0;

	/** Destruction tokens of its team (DestructionTokensPerTeam, or the forced count). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	int32 TeamTokensMax = 0;

	/** True while the bot is paused by the debug. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	bool bPaused = false;

	/** True while the bot is muted (Mute, or Solo on another bot): paused, it takes no decision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	bool bMuted = false;

	/** True when the bot is the Solo bot (every other bot is muted). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	bool bSolo = false;

	/** True for a goalkeeper bot (intent brain, no Behavior Tree): the Goalkeeper fields below are filled, the field ones stay empty. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug|Goalkeeper")
	bool bGoalkeeper = false;

	/** Goalkeeper: intent of this frame, in English. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug|Goalkeeper")
	FString GoalkeeperIntent;

	/** Goalkeeper: step of the No threat branch (Patrol, Fetch, Place, Settle, Supporter, Support, or -). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug|Goalkeeper")
	FString KeeperTask;

	/** Goalkeeper: true when its goal is threatened. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug|Goalkeeper")
	bool bThreat = false;

	/** Goalkeeper: share (0..1) of the shield grid blocked at the last measure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug|Goalkeeper")
	float ShieldCoverage = 0.f;

	/** Goalkeeper: true when the last measure certified the shield. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug|Goalkeeper")
	bool bShieldCertified = false;
};

/** Team data shown by the debug tools: destruction tokens and the walls known as unbreakable. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AITeamInfo
{
	GENERATED_BODY()

	/** Team (0 red, 1 blue). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	int32 TeamIndex = -1;

	/** Bots holding a destruction token. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TArray<TObjectPtr<APawn>> TokenHolders;

	/** Number of tokens of the team. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	int32 TokensMax = 0;

	/** Walls remembered as unbreakable by the team. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AIDebug")
	TArray<TObjectPtr<AActor>> UnbreakableWalls;
};

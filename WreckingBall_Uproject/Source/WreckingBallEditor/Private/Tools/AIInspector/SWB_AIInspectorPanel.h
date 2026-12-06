// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Debug/WB_AIDebugStyleProfile.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "Tools/WB_ToolsSettings.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class AController;
class ITableRow;
class STableViewBase;
class UWB_AIDebugSubsystem;
class STextBlock;
class SVerticalBox;
struct FSlateBrush;

/**
 * WB Tools > Debug > AI Inspector (devis outils de debug de l'IA, lots 1 to 6): toolbar (Play / Stop, pause, step, overrides counter, cameras,
 * labels, 3D layers, overhead texts, pages), bot list (mixing table with Solo / Mute, field bots and goalkeepers), priority ladder with its hover
 * and switches, decision log, bot card, page of every switch and coordinator lock, and the Tests page (provoked situations, seed, presets).
 * Laid out like the mockup with the colors of DA_AIDebugStyle_Default. Reads and drives the PIE world only through the runtime API of the AI
 * (UWB_AIDebugSubsystem). Each section is rebuilt only when what it shows changes (its signature); the values that move all the time
 * (reasons, conditions, card values, clock) are read by the widgets themselves, so a hover or a scroll is never reset by a refresh.
 */
class SWB_AIInspectorPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWB_AIInspectorPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SWB_AIInspectorPanel() override;

private:
	/** A block of the bot card: title and its rows (name, value). */
	struct FCardBlock
	{
		FString Title;
		TArray<TPair<FString, FString>> Rows;
	};

	// ---- Refresh ----
	EActiveTimerReturnType OnRefreshTimer(double InCurrentTime, float InDeltaTime);
	/** Reads the PIE world, rebuilds the sections whose signature changed (all of them when bForce), updates the live parts. */
	void Refresh(bool bForce);
	void UpdateCache(UWB_AIDebugSubsystem* Debug);
	FString MakeToolbarKey(UWB_AIDebugSubsystem* Debug) const;
	FString MakeBotListKey(UWB_AIDebugSubsystem* Debug) const;
	FString MakeCenterKey(UWB_AIDebugSubsystem* Debug) const;
	FString MakeCardKey() const;
	void BuildToolbar();
	void BuildBotList();
	void BuildCenter();
	void BuildCard();
	/** Conditions of the hovers and the unfolded active branch: rebuilt only when they change. */
	bool UpdateLadder();
	/** Items of the decision log list: refreshed only when the log changes (the scroll stays). */
	bool UpdateLog();
	void CollectCard(UWB_AIDebugSubsystem* Debug, AController* Bot, TArray<FCardBlock>& OutBlocks) const;

	// ---- Pieces ----
	TSharedRef<SWidget> MakeLadderRow(int32 Index);
	TSharedRef<SWidget> MakeHover(int32 Index);
	TSharedRef<SWidget> MakeStateShape(TAttribute<EWB_AIBranchStatus> Status, float Size);
	TSharedRef<SWidget> MakeSwitch(TAttribute<EWB_AIGateMode> Mode, const FGameplayTag& GateTag);
	TSharedRef<SWidget> MakeScopeSelector();
	void BuildLadderPage(UWB_AIDebugSubsystem* Debug);
	void BuildSwitchesPage(UWB_AIDebugSubsystem* Debug);
	void BuildTestsPage(UWB_AIDebugSubsystem* Debug);
	TSharedRef<SWidget> MakeLog();
	TSharedRef<ITableRow> MakeLogRow(TSharedPtr<FWB_AILogEntry> Entry, const TSharedRef<STableViewBase>& OwnerTable);
	TSharedRef<SWidget> MakeCardBlock(const FCardBlock& Block);
	TSharedRef<SWidget> MakeSectionTitle(const FString& Title);
	TSharedRef<SWidget> MakeCardFrame(TSharedRef<SWidget> Content);
	TSharedRef<SWidget> MakeButton(const FString& Label, bool bEnabled, FOnClicked OnClicked, bool bChosen = false,
		TOptional<FLinearColor> TextColor = TOptional<FLinearColor>(), const FString& ToolTip = FString());

	/** Width for a wrap box in Column: its width at the last frame minus Reserved (what sits beside the wrap box). */
	float WrapWidth(const TSharedPtr<SVerticalBox>& Column, float Reserved) const;

	/** Branch Index of the cached ladder, none when the ladder has fewer rows. */
	const FWB_AIBranchState* CachedBranch(int32 Index) const;
	EWB_AIBranchStatus CachedStatus(int32 Index) const;
	/** Row of the active root branch of the cached ladder, INDEX_NONE when none is active. */
	int32 ActiveRootIndex() const;

	// ---- Style ----
	FSlateFontInfo Font(bool bMono, float PixelSize, FName Typeface = TEXT("Regular")) const;
	const FSlateBrush* Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f);
	const FSlateBrush* StatusBrush(EWB_AIBranchStatus Status, float Size);
	const FSlateBrush* StrikeBrush();
	FLinearColor Color(FLinearColor UWB_AIDebugStyleProfile::* Member) const;
	float Value(float UWB_AIDebugStyleProfile::* Member) const;

	// ---- Actions ----
	FReply OnSelectBot(TWeakObjectPtr<AController> Bot);
	FReply OnSelectPage(EWB_AIInspectorPage NewPage);
	FReply OnCopyLog();
	/** Play starts PIE in the active level viewport; Stop ends the running one. */
	FReply OnPlayStop();
	/** Click that runs Action on the subsystem of the PIE world (when there is one), then refreshes the panel. */
	FOnClicked Act(TFunction<void(UWB_AIDebugSubsystem&)> Action);
	/** Sets the switch of Tag at the scope chosen in the panel, with the value typed for it. */
	void ApplyGate(const FGameplayTag& GateTag, EWB_AIGateMode Mode);

	TStrongObjectPtr<UWB_AIInspectorListener> Listener;
	TStrongObjectPtr<UWB_AIDebugStyleProfile> Style;
	TMap<FString, TSharedPtr<FSlateBrush>> Brushes;

	TSharedPtr<SVerticalBox> ToolbarBox;
	TSharedPtr<SVerticalBox> LeftBox;
	TSharedPtr<SVerticalBox> CenterBox;
	TSharedPtr<SVerticalBox> RightBox;

	/** Selected bot, read from the subsystem at each refresh (the selection lives in the runtime: camera, labels, layers). */
	TWeakObjectPtr<AController> SelectedBot;
	EWB_AIInspectorPage Page = EWB_AIInspectorPage::Ladder;
	EWB_AIGateScope GateScope = EWB_AIGateScope::Bot;
	TMap<FGameplayTag, float> ForcedValues;
	bool bShowOverrides = false;
	bool bShowLayers = false;
	bool bShowOverhead = false;
	FString PresetName;
	int32 SeedValue = 0;
	FString LastMessage;
	TSet<EWB_AILogKind> HiddenLogKinds;

	// ---- Cache read by the widgets (updated at each refresh) ----
	FWB_AIDecisionSnapshot CachedSnapshot;
	bool bCachedGoalkeeper = false;
	TMap<TWeakObjectPtr<AController>, FString> BotSummaries;
	TMap<FString, FString> CardValues;
	TArray<FCardBlock> CardBlocks;

	// ---- Live parts of the ladder and the log ----
	TArray<TSharedPtr<SVerticalBox>> ConditionBoxes;
	TArray<FString> ConditionKeys;
	TArray<TSharedPtr<SVerticalBox>> ExpandBoxes;
	FString ExpandKey;
	TArray<TSharedPtr<FWB_AILogEntry>> LogItems;
	TSharedPtr<SListView<TSharedPtr<FWB_AILogEntry>>> LogList;
	FString LogKey;

	// ---- Signatures of the sections ----
	FString ToolbarSignature;
	FString BotListSignature;
	FString CenterSignature;
	FString CardSignature;

	/** A click of the panel: every section rebuilt at the next check. */
	bool bDirty = true;
	/** An event of the AI (decision, log, pause...): checked at most once per AIInspectorRefreshInterval. */
	bool bEventDirty = false;
	double NextSlowRefresh = 0.0;
	double NextEventRefresh = 0.0;
	bool bWasInPIE = false;
};

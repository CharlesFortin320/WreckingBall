// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Debug/WB_AIDebugStyleProfile.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "Tools/WB_ToolsSettings.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class AController;
class UWB_AIDebugSubsystem;
class STextBlock;
class SVerticalBox;
struct FSlateBrush;

/**
 * WB Tools > Debug > AI Inspector (devis outils de debug de l'IA, lots 1 to 6): toolbar (pause, step, overrides counter, cameras, labels,
 * 3D layers, pages), bot list (mixing table with Solo / Mute), priority ladder with its hover and switches, decision log, bot card, page of every switch
 * and coordinator lock, and the Tests page (provoked situations, seed, presets). Laid out like the mockup with the colors of DA_AIDebugStyle_Default.
 * Reads and drives the PIE world only through the runtime API of the field AI (UWB_AIDebugSubsystem), refreshed by its delegates and a slow refresh.
 */
class SWB_AIInspectorPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWB_AIInspectorPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SWB_AIInspectorPanel() override;

private:
	// ---- Refresh ----
	EActiveTimerReturnType OnRefreshTimer(double InCurrentTime, float InDeltaTime);
	void Rebuild();
	void BuildToolbar();
	void BuildBotList();
	void BuildCenter();
	void BuildCard();

	// ---- Pieces ----
	TSharedRef<SWidget> MakeLadderRow(int32 Number, const FWB_AIBranchState& Branch, const FWB_AIDecisionSnapshot& Snapshot, bool bExpand);
	TSharedRef<SWidget> MakeHover(int32 Number, const FWB_AIBranchState& Branch, const FWB_AIDecisionSnapshot& Snapshot);
	TSharedRef<SWidget> MakeStateShape(EWB_AIBranchStatus Status, float Size);
	TSharedRef<SWidget> MakeSwitch(EWB_AIGateMode Mode, const FGameplayTag& GateTag);
	TSharedRef<SWidget> MakeScopeSelector();
	void BuildLadderPage(UWB_AIDebugSubsystem* Debug);
	void BuildSwitchesPage(UWB_AIDebugSubsystem* Debug);
	void BuildTestsPage(UWB_AIDebugSubsystem* Debug);
	TSharedRef<SWidget> MakeLog();
	TSharedRef<SWidget> MakeCardBlock(const FString& Title, const TArray<TPair<FString, FString>>& Rows);
	TSharedRef<SWidget> MakeSectionTitle(const FString& Title);
	TSharedRef<SWidget> MakeCardFrame(TSharedRef<SWidget> Content);
	TSharedRef<SWidget> MakeButton(const FString& Label, bool bEnabled, FOnClicked OnClicked, bool bChosen = false, TOptional<FLinearColor> TextColor = TOptional<FLinearColor>());

	/** Width for a wrap box in Column: its width at the last frame minus Reserved (what sits beside the wrap box). */
	float WrapWidth(const TSharedPtr<SVerticalBox>& Column, float Reserved) const;

	// ---- Style ----
	FSlateFontInfo Font(bool bMono, float PixelSize, FName Typeface = TEXT("Regular")) const;
	const FSlateBrush* Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f);
	const FSlateBrush* StrikeBrush();
	FLinearColor Color(FLinearColor UWB_AIDebugStyleProfile::* Member) const;
	float Value(float UWB_AIDebugStyleProfile::* Member) const;

	// ---- Actions ----
	FReply OnSelectBot(TWeakObjectPtr<AController> Bot);
	FReply OnSelectPage(EWB_AIInspectorPage NewPage);
	FReply OnCopyLog();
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

	/** Selected bot, read from the subsystem at each rebuild (the selection lives in the runtime: camera, labels, layers). */
	TWeakObjectPtr<AController> SelectedBot;
	EWB_AIInspectorPage Page = EWB_AIInspectorPage::Ladder;
	EWB_AIGateScope GateScope = EWB_AIGateScope::Bot;
	TMap<FGameplayTag, float> ForcedValues;
	bool bShowOverrides = false;
	bool bShowLayers = false;
	FString PresetName;
	int32 SeedValue = 0;
	FString LastMessage;
	TSet<EWB_AILogKind> HiddenLogKinds;
	/** A click of the panel: rebuilt at the next check. */
	bool bDirty = true;
	/** An event of the AI (decision, log, pause...): rebuilt at most once per AIInspectorRefreshInterval, so a 4v4 does not rebuild the panel every tenth of a second. */
	bool bEventDirty = false;
	double NextSlowRefresh = 0.0;
	double NextEventRebuild = 0.0;
	bool bWasInPIE = false;
};

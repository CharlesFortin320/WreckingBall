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
class STextBlock;
class SVerticalBox;
struct FSlateBrush;

/**
 * WB Tools > Debug > AI Inspector (devis outils de debug de l'IA, lots 1 and 2): toolbar, bot list (mixing table), priority ladder with its hover,
 * decision log and bot card, laid out like the mockup with the colors of DA_AIDebugStyle_Default. Reads the PIE world through the runtime API of the
 * field AI, refreshed by its delegates and a slow refresh for the values that change all the time. Switches, Solo / Mute, Pause, cameras and layers
 * are shown inactive until their lots (3 to 5).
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
	TSharedRef<SWidget> MakeSwitch(EWB_AIGateMode Mode);
	TSharedRef<SWidget> MakeLog();
	TSharedRef<SWidget> MakeCardBlock(const FString& Title, const TArray<TPair<FString, FString>>& Rows);
	TSharedRef<SWidget> MakeSectionTitle(const FString& Title);
	TSharedRef<SWidget> MakeCardFrame(TSharedRef<SWidget> Content);
	TSharedRef<SWidget> MakeButton(const FString& Label, bool bEnabled, FOnClicked OnClicked, bool bChosen = false);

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

	TStrongObjectPtr<UWB_AIInspectorListener> Listener;
	TStrongObjectPtr<UWB_AIDebugStyleProfile> Style;
	TMap<FString, TSharedPtr<FSlateBrush>> Brushes;

	TSharedPtr<SVerticalBox> ToolbarBox;
	TSharedPtr<SVerticalBox> LeftBox;
	TSharedPtr<SVerticalBox> CenterBox;
	TSharedPtr<SVerticalBox> RightBox;

	TWeakObjectPtr<AController> SelectedBot;
	EWB_AIInspectorPage Page = EWB_AIInspectorPage::Ladder;
	TSet<EWB_AILogKind> HiddenLogKinds;
	bool bDirty = true;
	double NextSlowRefresh = 0.0;
	bool bWasInPIE = false;
};

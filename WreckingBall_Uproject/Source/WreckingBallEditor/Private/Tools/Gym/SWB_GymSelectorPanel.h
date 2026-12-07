// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Gym/WB_GymSelectorLibrary.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class STextBlock;
class UWB_GymDefinition;

/** One row of Gym Mode > Gyms: a group header (one per match format) or a gym. */
struct FWB_GymListItem
{
	/** The gym of the row. None for a group header. */
	TWeakObjectPtr<UWB_GymDefinition> Gym;
	/** Gym name (GymName), or the title of a group header. */
	FText Label;
	/** Group header: number of gyms of the group, e.g. "(3)". */
	FText Count;
	/** Summary of the gym definition (UWB_GymSelectorLibrary::GetGymSummary). */
	FText Definition;
	/** Group header: the match format of the group (None: default format). */
	TWeakObjectPtr<UObject> FormatAsset;
	bool bHeader = false;

	bool IsHeader() const { return bHeader; }
};

/** One row of Gym Mode > Levels: a group header (Official, Gym, Unsorted) or a map. */
struct FWB_LevelListItem
{
	/** Map package. Empty for a group header. */
	FString MapPackage;
	/** Title of a group header. */
	FText Header;
	/** Group header: number of maps of the group, e.g. "(6)". */
	FText Count;
	/** Sub-levels of the map, short names joined (e.g. "Gameplay, Layout, Light"). */
	FString SubLevels;
	EWB_LevelCategory Category = EWB_LevelCategory::Unsorted;

	bool IsHeader() const { return MapPackage.IsEmpty(); }
};

/**
 * WB Tools > Gym Mode: turns the open map into a gym and chooses the gym (always read from the map itself), the personal
 * Player 1 camera preference, and the list of the levels of the project (double-click to save and open one).
 * Gyms: grouped by match format, natural order; each row shows the gym, a summary of its definition and its DataAsset,
 * with a magnifier (select it in the Content Browser) and a pencil (open it to edit).
 */
class SWB_GymSelectorPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWB_GymSelectorPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SWB_GymSelectorPanel() override;

private:
	void Refresh();
	void ApplyState(const FWB_GymModeState& NewState);
	void OnGymModeChanged(ECheckBoxState NewState);
	void OnGymSelected(TSharedPtr<FWB_GymListItem> Item, ESelectInfo::Type SelectInfo);
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FWB_GymListItem> Item, const TSharedRef<STableViewBase>& OwnerTable);
	void OnMapOpened(const FString& Filename, bool bAsTemplate);
	void OnEndPIE(bool bIsSimulating);

	/** Levels: rebuilt from the Asset Registry, then filtered by the search text. */
	void RefreshLevels();
	void ApplyLevelFilter();
	TSharedRef<ITableRow> OnGenerateLevelRow(TSharedPtr<FWB_LevelListItem> Item, const TSharedRef<STableViewBase>& OwnerTable);
	void OnLevelDoubleClicked(TSharedPtr<FWB_LevelListItem> Item);

	/** Gyms: rebuilt from the project, grouped by match format, then filtered by the search text. */
	void ApplyGymFilter();

	FWB_GymModeState State;
	/** Every gym (no header), in natural order. */
	TArray<TSharedPtr<FWB_GymListItem>> AllGyms;
	/** Rows shown: group headers and the gyms that pass GymFilter. */
	TArray<TSharedPtr<FWB_GymListItem>> Gyms;
	FString GymFilter;
	TSharedPtr<SListView<TSharedPtr<FWB_GymListItem>>> ListView;
	TSharedPtr<STextBlock> MapText;
	TSharedPtr<STextBlock> WarningsText;

	TArray<TSharedPtr<FWB_LevelListItem>> AllLevels;
	TArray<TSharedPtr<FWB_LevelListItem>> LevelRows;
	TSharedPtr<SListView<TSharedPtr<FWB_LevelListItem>>> LevelList;
	FString LevelFilter;
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"
#include "Tools/SortLevel/WB_SortLevelLibrary.h"
#include "Widgets/Views/SListView.h"

/**
 * WB Tools > Level > Sort Level: the preview of the moves (read again at each Refresh and map change), then Apply.
 * Content: the preview (summary, warnings, moves, skipped groups); click a move to select its actor. Status zone: the last Apply.
 */
class SWB_SortLevelPanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_SortLevelPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Reads the preview again. */
	virtual void Refresh() override;

private:
	FReply OnApplyClicked();
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FWB_SortLevelMove> Item, const TSharedRef<STableViewBase>& OwnerTable);

	/** Last preview. */
	FWB_SortLevelReport Preview;
	TArray<TSharedPtr<FWB_SortLevelMove>> Rows;
	TSharedPtr<SListView<TSharedPtr<FWB_SortLevelMove>>> ListView;
};

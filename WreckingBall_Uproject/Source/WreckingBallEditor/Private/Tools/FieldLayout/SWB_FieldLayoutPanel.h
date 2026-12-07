// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/FieldLayout/WB_FieldLayoutLibrary.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class STextBlock;

/** WB Tools > Level > Field Layout (devis field-layout, lot 5): find or create the layout, generate the default one, validate, debug in game. */
class SWB_FieldLayoutPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWB_FieldLayoutPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply OnFindOrCreateClicked();
	FReply OnGenerateClicked();
	FReply OnValidateClicked();
	void OnDebugChanged(ECheckBoxState State);
	ECheckBoxState GetDebugState() const;
	void ShowReport(const FWB_FieldLayoutReport& Report);
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FWB_FieldLayoutIssue> Item, const TSharedRef<STableViewBase>& OwnerTable);
	void OnIssueSelected(TSharedPtr<FWB_FieldLayoutIssue> Item, ESelectInfo::Type SelectInfo);

	TArray<TSharedPtr<FWB_FieldLayoutIssue>> Rows;
	TSharedPtr<SListView<TSharedPtr<FWB_FieldLayoutIssue>>> ListView;
	TSharedPtr<STextBlock> SummaryText;
	TSharedPtr<STextBlock> MessagesText;
	/** State of the last report: error (red ring), warning (amber square) or valid (green disc). */
	EWB_ToolsStatus SummaryStatus = EWB_ToolsStatus::Neutral;
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/FieldLayout/WB_FieldLayoutLibrary.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"
#include "Widgets/Views/SListView.h"

/**
 * WB Tools > Level > Field Layout (devis field-layout, lot 5): find or create the layout, generate the default one, validate, debug in game.
 * Content: the state of the layout and its problems (click selects the actor). Status zone: the last action.
 */
class SWB_FieldLayoutPanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_FieldLayoutPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Refresh() override;

private:
	FReply OnFindOrCreateClicked();
	FReply OnGenerateClicked();
	FReply OnValidateClicked();
	void OnDebugChanged(ECheckBoxState State);
	ECheckBoxState GetDebugState() const;
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FWB_ToolMessage> Item, const TSharedRef<STableViewBase>& OwnerTable);

	/** Last state read (summary, status and one message per problem). */
	FWB_ToolResult State;
	TArray<TSharedPtr<FWB_ToolMessage>> Rows;
	TSharedPtr<SListView<TSharedPtr<FWB_ToolMessage>>> ListView;
};

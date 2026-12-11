// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"
#include "Tools/UIKit/WB_UIKitLibrary.h"
#include "Widgets/Views/SListView.h"

/**
 * WB Tools > Content > UI Palette: the values of the text styles, button styles and material instances that differ from the UI palette
 * (read again at each Refresh), then Apply. Click a row to select its asset.
 */
class SWB_UIKitPanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_UIKitPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Reads the preview again. */
	virtual void Refresh() override;

private:
	FReply OnApplyClicked();
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FWB_UIKitChange> Item, const TSharedRef<STableViewBase>& OwnerTable);

	/** Last preview. */
	FWB_UIKitReport Preview;
	TArray<TSharedPtr<FWB_UIKitChange>> Rows;
	TSharedPtr<SListView<TSharedPtr<FWB_UIKitChange>>> ListView;
};

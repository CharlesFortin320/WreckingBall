// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Capture/WB_CaptureLibrary.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"
#include "Widgets/Views/SListView.h"

/**
 * WB Tools > Content > UI Captures: the ball icons and map shots the menus show (read again at each Refresh), whether their texture exists,
 * and the capture buttons. Click a row to select its texture (or its source when the texture does not exist yet).
 */
class SWB_UICapturesPanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_UICapturesPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Reads the preview again. */
	virtual void Refresh() override;

private:
	FReply RunAndRefresh(TFunction<void()> Action);
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FWB_CaptureItem> Item, const TSharedRef<STableViewBase>& OwnerTable);

	/** Last preview. */
	FWB_CaptureReport Preview;
	TArray<TSharedPtr<FWB_CaptureItem>> Rows;
	TSharedPtr<SListView<TSharedPtr<FWB_CaptureItem>>> ListView;
};

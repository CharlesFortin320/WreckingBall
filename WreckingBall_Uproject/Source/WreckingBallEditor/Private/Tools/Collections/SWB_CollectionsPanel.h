// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Collections/WB_CollectionsLibrary.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"
#include "Widgets/Views/SListView.h"

class SVerticalBox;

/**
 * WB Tools > Content > Collections: master tags to show, preview (read again at each Refresh and master tag change), update of the local
 * collections. Status zone: the last update.
 */
class SWB_CollectionsPanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_CollectionsPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Reads the master tags and the preview again. */
	virtual void Refresh() override;

private:
	void RebuildMasterTags();
	TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FWB_CollectionChange> Item, const TSharedRef<STableViewBase>& OwnerTable);

	/** Last preview. */
	FWB_CollectionsReport Preview;
	TSharedPtr<SVerticalBox> MasterTagsBox;
	TArray<TSharedPtr<FWB_CollectionChange>> Rows;
	TSharedPtr<SListView<TSharedPtr<FWB_CollectionChange>>> ListView;
};

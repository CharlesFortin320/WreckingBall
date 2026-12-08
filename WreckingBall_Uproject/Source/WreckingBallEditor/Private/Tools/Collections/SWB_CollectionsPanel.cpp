// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Collections/SWB_CollectionsPanel.h"

#include "Misc/Paths.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"

#define LOCTEXT_NAMESPACE "WBCollectionsPanel"

namespace WBCollectionsPanel
{
	const FName ColumnChange(TEXT("Change"));
	const FName ColumnCollection(TEXT("Collection"));
	const FName ColumnAsset(TEXT("Asset"));

	class SChangeRow : public SMultiColumnTableRow<TSharedPtr<FWB_CollectionChange>>
	{
	public:
		SLATE_BEGIN_ARGS(SChangeRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, TSharedPtr<FWB_CollectionChange> InItem)
		{
			Item = InItem;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Style(&FWB_ToolsStyle::Get().ListRowStyle()), OwnerTable);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
		{
			FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
			if (ColumnName == ColumnChange)
			{
				// Added: green disc. Removed: amber square (the asset leaves a collection).
				return SNew(SBox).Padding(S.CellPadding())
				[
					S.MakeStatusLine(Item->bAdded ? LOCTEXT("Added", "+ add") : LOCTEXT("Removed", "- remove"),
						Item->bAdded ? EWB_ToolsStatus::Success : EWB_ToolsStatus::Warning, /*bWrap=*/false)
				];
			}
			if (ColumnName == ColumnCollection)
			{
				return SNew(SBox).Padding(S.CellPadding())
				[
					SNew(STextBlock).Text(FText::FromString(Item->Collection)).Font(S.MonoFont(true))
				];
			}
			const FString Name = FPaths::GetBaseFilename(Item->Asset);
			return SNew(SBox).Padding(S.CellPadding())
			[
				SNew(STextBlock).Text(FText::FromString(Name)).ToolTipText(FText::FromString(Item->Asset)).Font(S.MonoFont(true))
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
			];
		}

	private:
		TSharedPtr<FWB_CollectionChange> Item;
	};
}

void SWB_CollectionsPanel::Construct(const FArguments& InArgs)
{
	using namespace WBCollectionsPanel;
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Builds your local collections from the collection tags (Collection.*). Check the master tags you want to see: unchecked ones are removed from your collections. Tag a Blueprint or a Data Asset with the Collections button of its editor, or right-click > Collection Tags... in the Content Browser. The list shows what Update Collections would change.");
	Layout.Actions =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			S.MakeButton(LOCTEXT("Update", "Update Collections"), true,
				FOnClicked::CreateLambda([this]()
				{
					// The result goes to the status zone and the toast through Report (inside UpdateCollections).
					UWB_CollectionsLibrary::UpdateCollections();
					Refresh();
					return FReply::Handled();
				}), false,
				TOptional<FLinearColor>(), LOCTEXT("UpdateTip", "Builds your local collections from the tags."))
		];
	Layout.Content =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			S.MakeToolSectionTitle(LOCTEXT("Masters", "Master tags"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(Step * 2.f, Step, 0.f, Step * 3.f)
		[
			SAssignNew(MasterTagsBox, SVerticalBox)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			S.MakeStatusLine(
				TAttribute<FText>::CreateLambda([this]() { return FText::FromString(Preview.Result.Summary); }),
				TAttribute<EWB_ToolsStatus>::CreateLambda([this]() { return Preview.Result.Status; }))
		]
		+ SVerticalBox::Slot().AutoHeight().MaxHeight(Step * 35.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				S.MakeStatusBlock(SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]() { return FText::FromString(Preview.Result.JoinMessages()); }),
					EWB_ToolsStatus::Warning)
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, Step * 2.f, 0.f, 0.f)
		[
			SAssignNew(ListView, SListView<TSharedPtr<FWB_CollectionChange>>)
			.ListItemsSource(&Rows)
			.SelectionMode(ESelectionMode::Single)
			.OnGenerateRow(this, &SWB_CollectionsPanel::OnGenerateRow)
			.OnSelectionChanged_Lambda([](TSharedPtr<FWB_CollectionChange> Item, ESelectInfo::Type)
			{
				if (Item)
				{
					FWB_ToolsEditorUtils::SelectObject(FSoftObjectPath(Item->Asset));
				}
			})
			.HeaderRow
			(
				SNew(SHeaderRow)
				.Style(&S.ListHeaderStyle())
				+ S.MakeColumn(ColumnChange, LOCTEXT("ColChange", "Change"), 0.12f)
				+ S.MakeColumn(ColumnCollection, LOCTEXT("ColCollection", "Collection"), 0.25f)
				+ S.MakeColumn(ColumnAsset, LOCTEXT("ColAsset", "Asset"), 0.63f)
			)
		];

	ConstructToolPanel(WBToolIds::Collections, Layout);
}

void SWB_CollectionsPanel::Refresh()
{
	RebuildMasterTags();
	Preview = UWB_CollectionsLibrary::PreviewCollections();
	Rows.Reset();
	for (const FWB_CollectionChange& Change : Preview.Changes)
	{
		Rows.Add(MakeShared<FWB_CollectionChange>(Change));
	}
	if (ListView.IsValid())
	{
		ListView->RequestListRefresh();
	}
}

void SWB_CollectionsPanel::RebuildMasterTags()
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	if (!MasterTagsBox.IsValid())
	{
		return;
	}
	MasterTagsBox->ClearChildren();
	const TArray<FGameplayTag> Masters = UWB_CollectionsLibrary::GetMasterTags();
	if (Masters.Num() == 0)
	{
		MasterTagsBox->AddSlot().AutoHeight()
		[
			S.MakeStatusLine(LOCTEXT("NoMasters", "No master tag: add children to the collection root tag (Project Settings > Gameplay Tags)."), EWB_ToolsStatus::Warning)
		];
		return;
	}
	for (const FGameplayTag& Master : Masters)
	{
		MasterTagsBox->AddSlot().AutoHeight().Padding(0.f, S.Step() * 0.5f)
		[
			SNew(SCheckBox)
			.Style(&S.CheckBoxStyle())
			.IsChecked_Lambda([Master]() { return UWB_CollectionsLibrary::IsMasterTagEnabled(Master) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this, Master](ECheckBoxState State)
			{
				UWB_CollectionsLibrary::SetMasterTagEnabled(Master, State == ECheckBoxState::Checked);
				RequestRefresh();
			})
			[
				SNew(STextBlock).Text(FText::FromString(Master.ToString())).Font(S.MonoFont())
			]
		];
	}
}

TSharedRef<ITableRow> SWB_CollectionsPanel::OnGenerateRow(TSharedPtr<FWB_CollectionChange> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(WBCollectionsPanel::SChangeRow, OwnerTable, Item);
}

#undef LOCTEXT_NAMESPACE

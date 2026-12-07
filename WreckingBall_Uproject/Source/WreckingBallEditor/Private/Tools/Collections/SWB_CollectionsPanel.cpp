// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Collections/SWB_CollectionsPanel.h"

#include "Misc/Paths.h"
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
				.ColorAndOpacity(S.Color(&UWB_AIDebugStyleProfile::TextSecondary))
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
	S.Reload();
	const float Step = S.Step();

	ChildSlot
	[
		S.MakePanel(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
			[
				S.MakeSecondaryText(LOCTEXT("Help", "Builds your local collections from the collection tags (Collection.*). Check the master tags you want to see: unchecked ones are removed from your collections. Tag a Blueprint or a Data Asset with the Collections button of its editor, or right-click > Collection Tags... in the Content Browser."))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				S.MakeToolSectionTitle(LOCTEXT("Masters", "Master tags"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Step * 2.f, Step, 0.f, Step * 3.f)
			[
				SAssignNew(MasterTagsBox, SVerticalBox)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 2.f, 0.f)
				[
					S.MakeButton(LOCTEXT("Preview", "Preview"), true,
						FOnClicked::CreateLambda([this]() { ShowReport(UWB_CollectionsLibrary::PreviewCollections()); return FReply::Handled(); }), false,
						TOptional<FLinearColor>(), LOCTEXT("PreviewTip", "Lists what the update would change, without changing your collections."))
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					S.MakeButton(LOCTEXT("Update", "Update Collections"), true,
						FOnClicked::CreateLambda([this]() { ShowReport(UWB_CollectionsLibrary::UpdateCollections()); return FReply::Handled(); }), false,
						TOptional<FLinearColor>(), LOCTEXT("UpdateTip", "Builds your local collections from the tags."))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 3.f, 0.f, Step * 2.f)
			[
				SAssignNew(SummaryText, STextBlock).AutoWrapText(true).Font(S.BodyFont())
			]
			+ SVerticalBox::Slot().AutoHeight().MaxHeight(Step * 35.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					S.MakeStatusBlock(SAssignNew(WarningsText, STextBlock).AutoWrapText(true), EWB_ToolsStatus::Warning)
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, Step * 2.f, 0.f, 0.f)
			[
				SAssignNew(ListView, SListView<TSharedPtr<FWB_CollectionChange>>)
				.ListItemsSource(&Rows)
				.OnGenerateRow(this, &SWB_CollectionsPanel::OnGenerateRow)
				.HeaderRow
				(
					SNew(SHeaderRow)
					.Style(&S.ListHeaderStyle())
					+ S.MakeColumn(ColumnChange, LOCTEXT("ColChange", "Change"), 0.12f)
					+ S.MakeColumn(ColumnCollection, LOCTEXT("ColCollection", "Collection"), 0.25f)
					+ S.MakeColumn(ColumnAsset, LOCTEXT("ColAsset", "Asset"), 0.63f)
				)
			])
	];
	RebuildMasterTags();
	SummaryText->SetText(LOCTEXT("NoPreview", "Check the master tags, then Preview or Update Collections."));
}

void SWB_CollectionsPanel::RebuildMasterTags()
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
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
			.OnCheckStateChanged_Lambda([Master](ECheckBoxState State) { UWB_CollectionsLibrary::SetMasterTagEnabled(Master, State == ECheckBoxState::Checked); })
			[
				SNew(STextBlock).Text(FText::FromString(Master.ToString())).Font(S.MonoFont())
			]
		];
	}
}

void SWB_CollectionsPanel::ShowReport(const FWB_CollectionsReport& Report)
{
	Rows.Reset();
	int32 NumAdded = 0;
	for (const FWB_CollectionChange& Change : Report.Changes)
	{
		Rows.Add(MakeShared<FWB_CollectionChange>(Change));
		NumAdded += Change.bAdded ? 1 : 0;
	}
	ListView->RequestListRefresh();

	SummaryText->SetText(FText::Format(LOCTEXT("Summary", "{0}: {1} collection(s), {2} created, {3} removed, {4} asset(s) added, {5} removed. Details in the Output Log (LogWBCollections)."),
		Report.bApplied ? LOCTEXT("Updated", "Updated") : LOCTEXT("PreviewDone", "Preview"),
		Report.NumCollections, Report.CreatedCollections.Num(), Report.RemovedCollections.Num(), NumAdded, Report.Changes.Num() - NumAdded));

	TArray<FString> Lines = Report.Warnings;
	if (Report.UntaggedClasses.Num() > 0)
	{
		Lines.Add(TEXT("Data Asset classes without collection tag (their assets go in Untagged): ") + FString::Join(Report.UntaggedClasses, TEXT(", ")));
	}
	if (Report.RemovedCollections.Num() > 0)
	{
		Lines.Add(TEXT("Removed (master tag unchecked): ") + FString::Join(Report.RemovedCollections, TEXT(", ")));
	}
	WarningsText->SetText(FText::FromString(FString::Join(Lines, TEXT("\n"))));
}

TSharedRef<ITableRow> SWB_CollectionsPanel::OnGenerateRow(TSharedPtr<FWB_CollectionChange> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(WBCollectionsPanel::SChangeRow, OwnerTable, Item);
}

#undef LOCTEXT_NAMESPACE

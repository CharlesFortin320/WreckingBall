// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/SortLevel/SWB_SortLevelPanel.h"

#include "Misc/MessageDialog.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"

#define LOCTEXT_NAMESPACE "WBSortLevelPanel"

namespace WBSortLevelPanel
{
	const FName ColumnActor(TEXT("Actor"));
	const FName ColumnFrom(TEXT("From"));
	const FName ColumnTo(TEXT("To"));
	const FName ColumnWarning(TEXT("Warning"));

	class SMoveRow : public SMultiColumnTableRow<TSharedPtr<FWB_SortLevelMove>>
	{
	public:
		SLATE_BEGIN_ARGS(SMoveRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, TSharedPtr<FWB_SortLevelMove> InItem)
		{
			Item = InItem;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Style(&FWB_ToolsStyle::Get().ListRowStyle()), OwnerTable);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
		{
			FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
			const FWB_SortLevelMove& Move = *Item;
			const FMargin CellPadding = S.CellPadding();
			if (ColumnName == ColumnActor)
			{
				// An actor without rule (to 99_Unsorted) is a warning: amber square and amber text.
				const FString Text = FString::Printf(TEXT("%s  (%s)"), *Move.ActorLabel, *Move.ActorClass);
				if (Move.bUnsorted)
				{
					return SNew(SBox).Padding(CellPadding).ToolTipText(FText::FromString(Text))
					[
						S.MakeStatusLine(FText::FromString(Text), EWB_ToolsStatus::Warning, /*bWrap=*/false)
					];
				}
				return SNew(SBox).Padding(CellPadding)[MakeText(Text, S.MonoFont(true), S.Color(&UWB_AIDebugStyleProfile::TextPrimary))];
			}
			if (ColumnName == ColumnFrom)
			{
				const FString Text = FString::Printf(TEXT("%s  |  %s"), Move.FromFolder.IsEmpty() ? TEXT("(root)") : *Move.FromFolder, *Move.FromLevel);
				return SNew(SBox).Padding(CellPadding)[MakeText(Text, S.MonoFont(true), S.Color(&UWB_AIDebugStyleProfile::TextSecondary))];
			}
			if (ColumnName == ColumnTo)
			{
				const FString Text = FString::Printf(TEXT("%s  |  %s"), *Move.ToFolder, *Move.ToLevel);
				return SNew(SBox).Padding(CellPadding)[MakeText(Text, S.MonoFont(true), S.Color(&UWB_AIDebugStyleProfile::TextPrimary))];
			}
			return SNew(SBox).Padding(CellPadding)[MakeText(Move.Warning, S.SmallFont(), S.StatusColor(EWB_ToolsStatus::Warning))];
		}

	private:
		static TSharedRef<SWidget> MakeText(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
		{
			return SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(Color).ToolTipText(FText::FromString(Text));
		}

		TSharedPtr<FWB_SortLevelMove> Item;
	};
}

void SWB_SortLevelPanel::Construct(const FArguments& InArgs)
{
	using namespace WBSortLevelPanel;
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	S.Reload();
	const float Step = S.Step();

	ChildSlot
	[
		S.MakePanel(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
			[
				S.MakeSecondaryText(LOCTEXT("Help", "Puts every actor of the open map in its Outliner folder and sub-level (rules: Project Settings > Editor > WB Tools > Sort Level Rules). Grouped and attached actors are never moved. Preview first, then Apply, then save the map."))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 2.f, 0.f)
				[
					S.MakeButton(LOCTEXT("Preview", "Preview"), true, FOnClicked::CreateSP(this, &SWB_SortLevelPanel::OnPreviewClicked), false,
						TOptional<FLinearColor>(), LOCTEXT("PreviewTip", "Lists what would move, without changing the map."))
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					S.MakeButton(LOCTEXT("Apply", "Apply"), TAttribute<bool>::CreateLambda([this]() { return bHasPreview; }),
						FOnClicked::CreateSP(this, &SWB_SortLevelPanel::OnApplyClicked), false,
						TOptional<FLinearColor>(), LOCTEXT("ApplyTip", "Moves the actors listed by the preview."))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 3.f, 0.f, Step * 2.f)
			[
				SAssignNew(SummaryText, STextBlock).AutoWrapText(true).Font(S.BodyFont())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				S.MakeStatusBlock(SAssignNew(WarningsText, STextBlock).AutoWrapText(true), EWB_ToolsStatus::Warning)
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, Step * 2.f)
			[
				SAssignNew(ListView, SListView<TSharedPtr<FWB_SortLevelMove>>)
				.ListItemsSource(&Rows)
				.OnGenerateRow(this, &SWB_SortLevelPanel::OnGenerateRow)
				.HeaderRow
				(
					SNew(SHeaderRow)
					.Style(&S.ListHeaderStyle())
					+ S.MakeColumn(ColumnActor, LOCTEXT("ColActor", "Actor"), 0.25f)
					+ S.MakeColumn(ColumnFrom, LOCTEXT("ColFrom", "From (folder | level)"), 0.25f)
					+ S.MakeColumn(ColumnTo, LOCTEXT("ColTo", "To (folder | level)"), 0.25f)
					+ S.MakeColumn(ColumnWarning, LOCTEXT("ColWarning", "To check"), 0.25f)
				)
			]
			+ SVerticalBox::Slot().AutoHeight().MaxHeight(Step * 40.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(GroupsText, STextBlock).AutoWrapText(true).Font(S.MonoFont(true))
					.ColorAndOpacity(S.Color(&UWB_AIDebugStyleProfile::TextSecondary))
				]
			])
	];
	SummaryText->SetText(LOCTEXT("NoPreview", "Click Preview to read the map."));
}

FReply SWB_SortLevelPanel::OnPreviewClicked()
{
	const FWB_SortLevelReport Report = UWB_SortLevelLibrary::PreviewSortLevel();
	bHasPreview = Report.Moves.Num() > 0;
	ShowReport(Report);
	return FReply::Handled();
}

FReply SWB_SortLevelPanel::OnApplyClicked()
{
	const FText Question = FText::Format(LOCTEXT("Confirm", "Move {0} actor(s) to their folder and sub-level? Folder changes can be undone; level moves may not. Check the \"To check\" column first."), Rows.Num());
	if (FMessageDialog::Open(EAppMsgType::YesNo, Question) != EAppReturnType::Yes)
	{
		return FReply::Handled();
	}
	const FWB_SortLevelReport Report = UWB_SortLevelLibrary::ApplySortLevel();
	bHasPreview = false;
	ShowReport(Report);
	return FReply::Handled();
}

void SWB_SortLevelPanel::ShowReport(const FWB_SortLevelReport& Report)
{
	Rows.Reset();
	int32 NumUnsorted = 0;
	for (const FWB_SortLevelMove& Move : Report.Moves)
	{
		Rows.Add(MakeShared<FWB_SortLevelMove>(Move));
		NumUnsorted += Move.bUnsorted ? 1 : 0;
	}
	ListView->RequestListRefresh();

	SummaryText->SetText(FText::Format(LOCTEXT("Summary", "{0}: {1} actor(s) to move, {2} unsorted, {3} already in place, {4} group(s) or attached actor(s) skipped. Details in the Output Log (LogWBSortLevel)."),
		Report.bApplied ? LOCTEXT("Applied", "Applied") : LOCTEXT("PreviewDone", "Preview"),
		Report.Moves.Num() - NumUnsorted, NumUnsorted, Report.NumAlreadySorted, Report.SkippedGroups.Num()));
	WarningsText->SetText(FText::FromString(FString::Join(Report.Warnings, TEXT("\n"))));
	GroupsText->SetText(Report.SkippedGroups.Num() > 0
		? FText::FromString(TEXT("Skipped (never moved):\n") + FString::Join(Report.SkippedGroups, TEXT("\n")))
		: FText::GetEmpty());
}

TSharedRef<ITableRow> SWB_SortLevelPanel::OnGenerateRow(TSharedPtr<FWB_SortLevelMove> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(WBSortLevelPanel::SMoveRow, OwnerTable, Item);
}

#undef LOCTEXT_NAMESPACE

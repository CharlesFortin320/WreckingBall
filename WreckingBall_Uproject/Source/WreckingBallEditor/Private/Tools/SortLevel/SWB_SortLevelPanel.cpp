// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/SortLevel/SWB_SortLevelPanel.h"

#include "Misc/MessageDialog.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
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
				return SNew(SBox).Padding(CellPadding)[MakeText(Text, S.MonoFont(true), S.Color(&UWB_ToolsStyleProfile::TextPrimary))];
			}
			if (ColumnName == ColumnFrom)
			{
				const FString Text = FString::Printf(TEXT("%s  |  %s"), Move.FromFolder.IsEmpty() ? TEXT("(root)") : *Move.FromFolder, *Move.FromLevel);
				return SNew(SBox).Padding(CellPadding)[MakeText(Text, S.MonoFont(true), S.Color(&UWB_ToolsStyleProfile::TextSecondary))];
			}
			if (ColumnName == ColumnTo)
			{
				const FString Text = FString::Printf(TEXT("%s  |  %s"), *Move.ToFolder, *Move.ToLevel);
				return SNew(SBox).Padding(CellPadding)[MakeText(Text, S.MonoFont(true), S.Color(&UWB_ToolsStyleProfile::TextPrimary))];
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
	const float Step = S.Step();

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Puts every actor of the open map in its Outliner folder and sub-level (rules: Project Settings > Editor > WB Tools > Sort Level Rules). Grouped and attached actors are never moved. Check the preview (Refresh reads the map again), then Apply, then save the map. Click a move to select its actor.");
	Layout.Actions =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			S.MakeButton(LOCTEXT("Apply", "Apply"), TAttribute<bool>::CreateLambda([this]() { return Rows.Num() > 0; }),
				FOnClicked::CreateSP(this, &SWB_SortLevelPanel::OnApplyClicked), false,
				TOptional<FLinearColor>(), LOCTEXT("ApplyTip", "Moves the actors listed by the preview."))
		];
	Layout.Content =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			S.MakeStatusLine(
				TAttribute<FText>::CreateLambda([this]() { return FText::FromString(Preview.Result.Summary); }),
				TAttribute<EWB_ToolsStatus>::CreateLambda([this]() { return Preview.Result.Status; }))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			// Map-wide warnings only: the warnings of each actor are in the "To check" column.
			S.MakeStatusBlock(SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
			{
				TArray<FString> Lines;
				for (const FWB_ToolMessage& Message : Preview.Result.Messages)
				{
					if (!Message.Object.IsValid())
					{
						Lines.Add(Message.Text);
					}
				}
				return FText::FromString(FString::Join(Lines, TEXT("\n")));
			}), EWB_ToolsStatus::Warning)
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, Step * 2.f)
		[
			SAssignNew(ListView, SListView<TSharedPtr<FWB_SortLevelMove>>)
			.ListItemsSource(&Rows)
			.SelectionMode(ESelectionMode::Single)
			.OnGenerateRow(this, &SWB_SortLevelPanel::OnGenerateRow)
			.OnSelectionChanged_Lambda([](TSharedPtr<FWB_SortLevelMove> Item, ESelectInfo::Type)
			{
				if (Item)
				{
					FWB_ToolsEditorUtils::SelectObject(Item->Actor);
				}
			})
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
				SNew(STextBlock).AutoWrapText(true).Font(S.MonoFont(true))
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
				.Text_Lambda([this]()
				{
					return Preview.SkippedGroups.Num() > 0
						? FText::FromString(TEXT("Skipped (never moved):\n") + FString::Join(Preview.SkippedGroups, TEXT("\n")))
						: FText::GetEmpty();
				})
			]
		];

	ConstructToolPanel(WBToolIds::SortLevel, Layout);
}

void SWB_SortLevelPanel::Refresh()
{
	Preview = UWB_SortLevelLibrary::PreviewSortLevel();
	Rows.Reset();
	for (const FWB_SortLevelMove& Move : Preview.Moves)
	{
		Rows.Add(MakeShared<FWB_SortLevelMove>(Move));
	}
	if (ListView.IsValid())
	{
		ListView->RequestListRefresh();
	}
}

FReply SWB_SortLevelPanel::OnApplyClicked()
{
	const FText Question = FText::Format(LOCTEXT("Confirm", "Move {0} actor(s) to their folder and sub-level? Folder changes can be undone; level moves may not. Check the \"To check\" column first."), Rows.Num());
	if (FMessageDialog::Open(EAppMsgType::YesNo, Question) != EAppReturnType::Yes)
	{
		return FReply::Handled();
	}
	// The result goes to the status zone and the toast through Report (inside ApplySortLevel); the preview is read again.
	UWB_SortLevelLibrary::ApplySortLevel();
	Refresh();
	return FReply::Handled();
}

TSharedRef<ITableRow> SWB_SortLevelPanel::OnGenerateRow(TSharedPtr<FWB_SortLevelMove> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(WBSortLevelPanel::SMoveRow, OwnerTable, Item);
}

#undef LOCTEXT_NAMESPACE

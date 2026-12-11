// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/UIKit/SWB_UIKitPanel.h"

#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"

#define LOCTEXT_NAMESPACE "WBUIKitPanel"

namespace WBUIKitPanel
{
	const FName ColumnAsset(TEXT("Asset"));
	const FName ColumnWhat(TEXT("What"));

	class SChangeRow : public SMultiColumnTableRow<TSharedPtr<FWB_UIKitChange>>
	{
	public:
		SLATE_BEGIN_ARGS(SChangeRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, TSharedPtr<FWB_UIKitChange> InItem)
		{
			Item = InItem;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Style(&FWB_ToolsStyle::Get().ListRowStyle()), OwnerTable);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
		{
			FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
			const bool bAsset = ColumnName == ColumnAsset;
			const FString Text = bAsset ? Item->Asset.GetAssetName() : Item->What;
			return SNew(SBox).Padding(S.CellPadding())
			[
				SNew(STextBlock).Text(FText::FromString(Text)).Font(S.MonoFont(true))
				.ToolTipText(FText::FromString(bAsset ? Item->Asset.ToString() : Item->What))
				.ColorAndOpacity(S.Color(bAsset ? &UWB_ToolsStyleProfile::TextPrimary : &UWB_ToolsStyleProfile::TextSecondary))
			];
		}

	private:
		TSharedPtr<FWB_UIKitChange> Item;
	};
}

void SWB_UIKitPanel::Construct(const FArguments& InArgs)
{
	using namespace WBUIKitPanel;
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Copies the UI palette (Project Settings > Game > Wrecking Ball UI) into the CommonUI text styles (TS_*), button styles (BS_Toy_*) and the material instances of the kit surfaces. Change DA_UIPalette, Refresh, check the list, then Apply: the changed assets are saved. Click a row to select its asset.");
	Layout.Actions =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			S.MakeButton(LOCTEXT("Apply", "Apply"), TAttribute<bool>::CreateLambda([this]() { return Rows.Num() > 0; }),
				FOnClicked::CreateSP(this, &SWB_UIKitPanel::OnApplyClicked), false,
				TOptional<FLinearColor>(), LOCTEXT("ApplyTip", "Writes the values listed below and saves the changed assets."))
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
			S.MakeStatusBlock(SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]()
			{
				return FText::FromString(Preview.Result.JoinMessages(EWB_ToolsStatus::Warning));
			}), EWB_ToolsStatus::Warning)
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, Step * 2.f)
		[
			SAssignNew(ListView, SListView<TSharedPtr<FWB_UIKitChange>>)
			.ListItemsSource(&Rows)
			.SelectionMode(ESelectionMode::Single)
			.OnGenerateRow(this, &SWB_UIKitPanel::OnGenerateRow)
			.OnSelectionChanged_Lambda([](TSharedPtr<FWB_UIKitChange> Item, ESelectInfo::Type)
			{
				if (Item)
				{
					FWB_ToolsEditorUtils::SelectObject(Item->Asset);
				}
			})
			.HeaderRow
			(
				SNew(SHeaderRow)
				.Style(&S.ListHeaderStyle())
				+ S.MakeColumn(ColumnAsset, LOCTEXT("ColAsset", "Asset"), 0.5f)
				+ S.MakeColumn(ColumnWhat, LOCTEXT("ColWhat", "Value"), 0.5f)
			)
		];

	ConstructToolPanel(WBToolIds::UIPalette, Layout);
}

void SWB_UIKitPanel::Refresh()
{
	Preview = UWB_UIKitLibrary::PreviewUIPalette();
	Rows.Reset();
	for (const FWB_UIKitChange& Change : Preview.Changes)
	{
		Rows.Add(MakeShared<FWB_UIKitChange>(Change));
	}
	if (ListView.IsValid())
	{
		ListView->RequestListRefresh();
	}
}

FReply SWB_UIKitPanel::OnApplyClicked()
{
	// The result goes to the status zone and the toast through Report (inside ApplyUIPalette); the preview is read again.
	UWB_UIKitLibrary::ApplyUIPalette();
	Refresh();
	return FReply::Handled();
}

TSharedRef<ITableRow> SWB_UIKitPanel::OnGenerateRow(TSharedPtr<FWB_UIKitChange> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(WBUIKitPanel::SChangeRow, OwnerTable, Item);
}

#undef LOCTEXT_NAMESPACE

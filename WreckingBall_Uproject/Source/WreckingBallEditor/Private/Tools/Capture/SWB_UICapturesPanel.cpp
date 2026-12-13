// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Capture/SWB_UICapturesPanel.h"

#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"

#define LOCTEXT_NAMESPACE "WBUICapturesPanel"

namespace WBUICapturesPanel
{
	const FName ColumnKind(TEXT("Kind"));
	const FName ColumnSource(TEXT("Source"));
	const FName ColumnTexture(TEXT("Texture"));
	const FName ColumnState(TEXT("State"));

	class SCaptureRow : public SMultiColumnTableRow<TSharedPtr<FWB_CaptureItem>>
	{
	public:
		SLATE_BEGIN_ARGS(SCaptureRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, TSharedPtr<FWB_CaptureItem> InItem)
		{
			Item = InItem;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Style(&FWB_ToolsStyle::Get().ListRowStyle()), OwnerTable);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
		{
			FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
			FString Text;
			FString ToolTip;
			bool bMono = true;
			bool bPrimary = false;
			if (ColumnName == ColumnKind)
			{
				Text = Item->Kind == EWB_CaptureKind::BallIcon ? TEXT("Ball icon") : TEXT("Map shot");
				bMono = false;
			}
			else if (ColumnName == ColumnSource)
			{
				Text = Item->Source.GetAssetName();
				ToolTip = Item->Source.ToString();
				bPrimary = true;
			}
			else if (ColumnName == ColumnTexture)
			{
				Text = Item->Texture.GetAssetName();
				ToolTip = Item->Texture.ToString();
			}
			else
			{
				Text = Item->bTextureExists ? TEXT("Update") : TEXT("Create");
				bMono = false;
			}
			return SNew(SBox).Padding(S.CellPadding())
			[
				SNew(STextBlock).Text(FText::FromString(Text)).Font(bMono ? S.MonoFont(true) : S.BodyFont())
				.ToolTipText(FText::FromString(ToolTip))
				.ColorAndOpacity(S.Color(bPrimary ? &UWB_ToolsStyleProfile::TextPrimary : &UWB_ToolsStyleProfile::TextSecondary))
			];
		}

	private:
		TSharedPtr<FWB_CaptureItem> Item;
	};
}

void SWB_UICapturesPanel::Construct(const FArguments& InArgs)
{
	using namespace WBUICapturesPanel;
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	const TAttribute<bool> Always(true);

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Captures the images the menus show instead of live 3D. Ball icons: each ball type (DA_Ball_*), alone in the ball studio (DA_CaptureStudio_Ball), on a transparent background; the texture goes in the Icon of its ball type. Map shots: each official map from its camera tagged MapShot. Settings in Project Settings > Editor > WB Tools > UI Captures. The textures are updated in place and saved (no undo for them).");
	Layout.Actions =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
		[
			S.MakeButton(LOCTEXT("Balls", "Capture Ball Icons"), Always,
				FOnClicked::CreateLambda([this]() { return RunAndRefresh([]() { UWB_CaptureLibrary::CaptureBallIcons(); }); }), false,
				TOptional<FLinearColor>(), LOCTEXT("BallsTip", "Captures the icon of every ball type and writes it in its Icon."))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
		[
			S.MakeButton(LOCTEXT("OpenMap", "Shoot Open Map"), TAttribute<bool>::CreateLambda([]() { return FWB_ToolsEditorUtils::IsMapOpen(); }),
				FOnClicked::CreateLambda([this]() { return RunAndRefresh([]() { UWB_CaptureLibrary::CaptureOpenMapShot(); }); }), false,
				TOptional<FLinearColor>(), LOCTEXT("OpenMapTip", "Shoots the open map from its MapShot camera."))
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			S.MakeButton(LOCTEXT("AllMaps", "Shoot All Official Maps"), Always,
				FOnClicked::CreateLambda([this]() { return RunAndRefresh([]() { UWB_CaptureLibrary::CaptureAllMapShots(); }); }), false,
				TOptional<FLinearColor>(), LOCTEXT("AllMapsTip", "Opens every official map in turn and shoots it, then opens the current map again. Save the open map first."))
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
			SAssignNew(ListView, SListView<TSharedPtr<FWB_CaptureItem>>)
			.ListItemsSource(&Rows)
			.SelectionMode(ESelectionMode::Single)
			.OnGenerateRow(this, &SWB_UICapturesPanel::OnGenerateRow)
			.OnSelectionChanged_Lambda([](TSharedPtr<FWB_CaptureItem> Item, ESelectInfo::Type)
			{
				if (Item)
				{
					FWB_ToolsEditorUtils::SelectObject(Item->bTextureExists ? Item->Texture : Item->Source);
				}
			})
			.HeaderRow
			(
				SNew(SHeaderRow)
				.Style(&S.ListHeaderStyle())
				+ S.MakeColumn(ColumnKind, LOCTEXT("ColKind", "Kind"), 0.15f)
				+ S.MakeColumn(ColumnSource, LOCTEXT("ColSource", "Source"), 0.35f)
				+ S.MakeColumn(ColumnTexture, LOCTEXT("ColTexture", "Texture"), 0.35f)
				+ S.MakeColumn(ColumnState, LOCTEXT("ColState", "Capture"), 0.15f)
			)
		];

	ConstructToolPanel(WBToolIds::UICaptures, Layout);
}

void SWB_UICapturesPanel::Refresh()
{
	Preview = UWB_CaptureLibrary::PreviewCaptures();
	Rows.Reset();
	for (const FWB_CaptureItem& Item : Preview.Items)
	{
		Rows.Add(MakeShared<FWB_CaptureItem>(Item));
	}
	if (ListView.IsValid())
	{
		ListView->RequestListRefresh();
	}
}

FReply SWB_UICapturesPanel::RunAndRefresh(TFunction<void()> Action)
{
	// The result goes to the status zone and the toast through Report (inside the Library); the preview is read again.
	Action();
	Refresh();
	return FReply::Handled();
}

TSharedRef<ITableRow> SWB_UICapturesPanel::OnGenerateRow(TSharedPtr<FWB_CaptureItem> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(WBUICapturesPanel::SCaptureRow, OwnerTable, Item);
}

#undef LOCTEXT_NAMESPACE

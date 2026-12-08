// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/FieldLayout/SWB_FieldLayoutPanel.h"

#include "HAL/IConsoleManager.h"
#include "Misc/MessageDialog.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WBFieldLayoutPanel"

void SWB_FieldLayoutPanel::Construct(const FArguments& InArgs)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();

	auto MakeButton = [this, &S](const FText& Label, const FText& Tip, FReply (SWB_FieldLayoutPanel::*Handler)()) -> TSharedRef<SWidget>
	{
		return S.MakeButton(Label, true, FOnClicked::CreateSP(this, Handler), false, TOptional<FLinearColor>(), Tip);
	};

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Tactical layout of the open map (BP_FieldLayout): two boundary splines cut the field into Upper / Center / Lower bands, two zone boxes give each team its defensive half, the gap between them is neutral. Generate a default layout, adjust the splines and boxes by hand, then validate and save the map. Click a problem to select the actor at fault.");
	Layout.Actions =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			MakeButton(LOCTEXT("FindOrCreate", "Find or Create"), LOCTEXT("FindOrCreateTip", "Selects the field layout of the map, or creates one in the folder and sub-level given by the Sort Level rules."), &SWB_FieldLayoutPanel::OnFindOrCreateClicked)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			MakeButton(LOCTEXT("Generate", "Generate Default Layout"), LOCTEXT("GenerateTip", "Bands in equal thirds between the two goals, one zone box per half with a neutral space. Asks before replacing an existing layout. Can be undone."), &SWB_FieldLayoutPanel::OnGenerateClicked)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 4.f, 0.f)
		[
			MakeButton(LOCTEXT("Validate", "Validate"), LOCTEXT("ValidateTip", "Checks the layout: one per map, splines that do not cross and reach the NavMesh ends, band widths, boxes, goals, spawn points."), &SWB_FieldLayoutPanel::OnValidateClicked)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SCheckBox)
			.Style(&S.CheckBoxStyle())
			.ToolTipText(LOCTEXT("DebugTip", "Console variable WB.FieldLayout.Debug: during Play, band ribbons on the floor and the band / zone of every character above its head."))
			.IsChecked(this, &SWB_FieldLayoutPanel::GetDebugState)
			.OnCheckStateChanged(this, &SWB_FieldLayoutPanel::OnDebugChanged)
			[
				SNew(STextBlock).Text(LOCTEXT("Debug", "Debug in Play")).Font(S.BodyFont())
			]
		];
	Layout.Content =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			S.MakeStatusLine(
				TAttribute<FText>::CreateLambda([this]() { return FText::FromString(State.Summary); }),
				TAttribute<EWB_ToolsStatus>::CreateLambda([this]() { return State.Status; }))
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SAssignNew(ListView, SListView<TSharedPtr<FWB_ToolMessage>>)
			.ListItemsSource(&Rows)
			.SelectionMode(ESelectionMode::Single)
			.OnGenerateRow(this, &SWB_FieldLayoutPanel::OnGenerateRow)
			.OnSelectionChanged_Lambda([](TSharedPtr<FWB_ToolMessage> Item, ESelectInfo::Type)
			{
				if (Item)
				{
					FWB_ToolsEditorUtils::SelectObject(Item->Object);
				}
			})
		];

	ConstructToolPanel(WBToolIds::FieldLayout, Layout);
}

void SWB_FieldLayoutPanel::Refresh()
{
	State = UWB_FieldLayoutLibrary::GetFieldLayoutState().Result;
	Rows.Reset();
	for (const FWB_ToolMessage& Message : State.Messages)
	{
		Rows.Add(MakeShared<FWB_ToolMessage>(Message));
	}
	if (ListView.IsValid())
	{
		ListView->RequestListRefresh();
	}
}

FReply SWB_FieldLayoutPanel::OnFindOrCreateClicked()
{
	// Selects the layout and reports to the status zone and the toast.
	UWB_FieldLayoutLibrary::FindOrCreateFieldLayout();
	Refresh();
	return FReply::Handled();
}

FReply SWB_FieldLayoutPanel::OnGenerateClicked()
{
	bool bOverwrite = false;
	if (UWB_FieldLayoutLibrary::GetFieldLayoutState().Layout)
	{
		const FText Question = LOCTEXT("ConfirmGenerate", "This map already has a field layout. Replace its splines and zone boxes with the default layout? (Edit > Undo brings them back.)");
		if (FMessageDialog::Open(EAppMsgType::YesNo, Question) != EAppReturnType::Yes)
		{
			return FReply::Handled();
		}
		bOverwrite = true;
	}
	UWB_FieldLayoutLibrary::GenerateDefaultLayout(bOverwrite);
	Refresh();
	return FReply::Handled();
}

FReply SWB_FieldLayoutPanel::OnValidateClicked()
{
	Refresh();
	FWB_ToolsEditorUtils::Report(WBToolIds::FieldLayout, State);
	return FReply::Handled();
}

void SWB_FieldLayoutPanel::OnDebugChanged(ECheckBoxState CheckState)
{
	UWB_FieldLayoutLibrary::SetDebugEnabled(CheckState == ECheckBoxState::Checked);
}

ECheckBoxState SWB_FieldLayoutPanel::GetDebugState() const
{
	const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("WB.FieldLayout.Debug"));
	return CVar && CVar->GetBool() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

TSharedRef<ITableRow> SWB_FieldLayoutPanel::OnGenerateRow(TSharedPtr<FWB_ToolMessage> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const FText Text = FText::FromString(Item->Text);
	return SNew(STableRow<TSharedPtr<FWB_ToolMessage>>, OwnerTable)
		.Style(&S.ListRowStyle())
		.Padding(FMargin(S.Step() * 2.f, S.Step()))
		.ToolTipText(Text)
		[
			S.MakeStatusLine(Text, Item->Status, /*bWrap=*/false)
		];
}

#undef LOCTEXT_NAMESPACE

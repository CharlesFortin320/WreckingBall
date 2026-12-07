// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/FieldLayout/SWB_FieldLayoutPanel.h"

#include "HAL/IConsoleManager.h"
#include "Match/FieldLayout/WB_FieldLayout.h"
#include "Misc/MessageDialog.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WBFieldLayoutPanel"

void SWB_FieldLayoutPanel::Construct(const FArguments& InArgs)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	S.Reload();
	const float Step = S.Step();

	auto MakeButton = [this, &S](const FText& Label, const FText& Tip, FReply (SWB_FieldLayoutPanel::*Handler)()) -> TSharedRef<SWidget>
	{
		return S.MakeButton(Label, true, FOnClicked::CreateSP(this, Handler), false, TOptional<FLinearColor>(), Tip);
	};

	ChildSlot
	[
		S.MakePanel(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
			[
				S.MakeSecondaryText(LOCTEXT("Help", "Tactical layout of the open map (BP_FieldLayout): two boundary splines cut the field into Upper / Center / Lower bands, two zone boxes give each team its defensive half, the gap between them is neutral. Generate a default layout, adjust the splines and boxes by hand, then validate and save the map. Click a problem to select the actor at fault."))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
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
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 3.f, 0.f, Step * 2.f)
			[
				S.MakeStatusBlock(SAssignNew(SummaryText, STextBlock).AutoWrapText(true),
					TAttribute<EWB_ToolsStatus>::CreateLambda([this]() { return SummaryStatus; }))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(MessagesText, STextBlock).AutoWrapText(true).Font(S.SmallFont())
				.ColorAndOpacity(S.Color(&UWB_AIDebugStyleProfile::TextSecondary))
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, Step * 2.f, 0.f, 0.f)
			[
				SAssignNew(ListView, SListView<TSharedPtr<FWB_FieldLayoutIssue>>)
				.ListItemsSource(&Rows)
				.SelectionMode(ESelectionMode::Single)
				.OnGenerateRow(this, &SWB_FieldLayoutPanel::OnGenerateRow)
				.OnSelectionChanged(this, &SWB_FieldLayoutPanel::OnIssueSelected)
			])
	];
	ShowReport(UWB_FieldLayoutLibrary::GetFieldLayoutState());
}

FReply SWB_FieldLayoutPanel::OnFindOrCreateClicked()
{
	const FWB_FieldLayoutReport Report = UWB_FieldLayoutLibrary::FindOrCreateFieldLayout();
	UWB_FieldLayoutLibrary::SelectActor(Report.Layout);
	ShowReport(Report);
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
	ShowReport(UWB_FieldLayoutLibrary::GenerateDefaultLayout(bOverwrite));
	return FReply::Handled();
}

FReply SWB_FieldLayoutPanel::OnValidateClicked()
{
	ShowReport(UWB_FieldLayoutLibrary::GetFieldLayoutState());
	return FReply::Handled();
}

void SWB_FieldLayoutPanel::OnDebugChanged(ECheckBoxState State)
{
	UWB_FieldLayoutLibrary::SetDebugEnabled(State == ECheckBoxState::Checked);
}

ECheckBoxState SWB_FieldLayoutPanel::GetDebugState() const
{
	const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("WB.FieldLayout.Debug"));
	return CVar && CVar->GetBool() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SWB_FieldLayoutPanel::ShowReport(const FWB_FieldLayoutReport& Report)
{
	Rows.Reset();
	for (const FWB_FieldLayoutIssue& Issue : Report.Issues)
	{
		Rows.Add(MakeShared<FWB_FieldLayoutIssue>(Issue));
	}
	ListView->RequestListRefresh();

	if (!Report.Layout)
	{
		SummaryText->SetText(LOCTEXT("NoLayout", "No field layout in the open map: click Find or Create, then Generate Default Layout."));
		SummaryStatus = EWB_ToolsStatus::Warning;
	}
	else
	{
		SummaryText->SetText(FText::Format(LOCTEXT("Summary", "{0} (in {1}): {2} error(s), {3} warning(s)."),
			FText::FromString(Report.Layout->GetActorLabel()), FText::FromString(Report.LevelName), Report.NumErrors, Report.NumWarnings));
		SummaryStatus = Report.NumErrors > 0 ? EWB_ToolsStatus::Error : (Report.NumWarnings > 0 ? EWB_ToolsStatus::Warning : EWB_ToolsStatus::Success);
	}
	MessagesText->SetText(FText::FromString(FString::Join(Report.Messages, TEXT("\n"))));
}

TSharedRef<ITableRow> SWB_FieldLayoutPanel::OnGenerateRow(TSharedPtr<FWB_FieldLayoutIssue> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const FString ActorLabel = Item->Actor ? Item->Actor->GetActorLabel() : FString(TEXT("-"));
	const FString Text = FString::Printf(TEXT("%s  [%s]  %s"), Item->bIsError ? TEXT("Error") : TEXT("Warning"), *ActorLabel, *Item->Message);
	return SNew(STableRow<TSharedPtr<FWB_FieldLayoutIssue>>, OwnerTable)
		.Style(&S.ListRowStyle())
		.Padding(FMargin(S.Step() * 2.f, S.Step()))
		.ToolTipText(FText::FromString(Text))
		[
			S.MakeStatusLine(FText::FromString(Text), Item->bIsError ? EWB_ToolsStatus::Error : EWB_ToolsStatus::Warning, /*bWrap=*/false)
		];
}

void SWB_FieldLayoutPanel::OnIssueSelected(TSharedPtr<FWB_FieldLayoutIssue> Item, ESelectInfo::Type SelectInfo)
{
	if (Item && Item->Actor)
	{
		UWB_FieldLayoutLibrary::SelectActor(Item->Actor);
	}
}

#undef LOCTEXT_NAMESPACE

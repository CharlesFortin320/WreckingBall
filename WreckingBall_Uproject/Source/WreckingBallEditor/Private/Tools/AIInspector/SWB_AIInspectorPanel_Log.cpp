// Fill out your copyright notice in the Description page of Project Settings.

// AI Inspector, Decision log: the list of the selected bot, its filters and the Markdown copy.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/AIInspector/SWB_AIInspectorPanelShared.h"

#define LOCTEXT_NAMESPACE "WBAIInspector"

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeLog()
{
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = SelectedBot.Get();

	TSharedRef<SHorizontalBox> Header = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("Log", "Decision log")).Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("SemiBold")))
			.ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(Txt(Debug && Bot ? FString::Printf(TEXT("| %s | filter:"), *Debug->GetBotDisplayName(Bot)) : FString()))
			.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
	for (EWB_AILogKind Kind : { EWB_AILogKind::Branch, EWB_AILogKind::Role, EWB_AILogKind::Draw, EWB_AILogKind::Debug })
	{
		Header->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Step * 2.f, 0.f, 0.f, 0.f)
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([this, Kind]() { return HiddenLogKinds.Contains(Kind) ? ECheckBoxState::Unchecked : ECheckBoxState::Checked; })
			.OnCheckStateChanged_Lambda([this, Kind](ECheckBoxState State)
			{
				if (State == ECheckBoxState::Checked)
				{
					HiddenLogKinds.Remove(Kind);
				}
				else
				{
					HiddenLogKinds.Add(Kind);
				}
				// Only the list changes: no rebuild of the page.
				UpdateLog();
			})
			[
				SNew(STextBlock).Text(Txt(KindLabel(Kind))).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
			]
		];
	}
	Header->AddSlot().FillWidth(1.f);
	Header->AddSlot().AutoWidth()
	[
		FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Copy as Markdown")), Debug && Bot, FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnCopyLog))
	];

	// The entries in their own scroll list of fixed height (LogHeight): the page does not grow, the scroll stays at each new entry.
	LogItems.Reset();
	LogKey.Reset();
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[Header];
	Box->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Border), 0.f))]];
	Box->AddSlot().AutoHeight()
	[
		SNew(SBox).HeightOverride(Value(&UWB_ToolsStyleProfile::LogHeight))
		[
			SAssignNew(LogList, SListView<TSharedPtr<FWB_AILogEntry>>)
			.ListItemsSource(&LogItems)
			.SelectionMode(ESelectionMode::None)
			.OnGenerateRow(this, &SWB_AIInspectorPanel::MakeLogRow)
		]
	];
	return FWB_ToolsStyle::Get().MakeCard(Box);
}

TSharedRef<ITableRow> SWB_AIInspectorPanel::MakeLogRow(TSharedPtr<FWB_AILogEntry> Entry, const TSharedRef<STableViewBase>& OwnerTable)
{
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
	return SNew(STableRow<TSharedPtr<FWB_AILogEntry>>, OwnerTable)
		.Style(&FWB_ToolsStyle::Get().ListRowStyle())
		.Padding(FMargin(Step * 3.f, Step * 1.5f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 3.f, 0.f)
			[
				SNew(SBox).WidthOverride(Step * 14.f)[SNew(STextBlock).Text(Txt(FormatClock(Entry->Time))).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextDim))]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 3.f, 0.f)
			[
				SNew(SBox).WidthOverride(Step * 14.f)[SNew(STextBlock).Text(Txt(KindLabel(Entry->Kind))).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::Link))]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock).Text(Txt(Entry->Text)).AutoWrapText(true).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::ConditionFalseTitle))
			]
		];
}

bool SWB_AIInspectorPanel::UpdateLog()
{
	if (!LogList.IsValid())
	{
		return false;
	}
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = SelectedBot.Get();
	const TArray<FWB_AILogEntry> Entries = Debug && Bot ? Debug->GetBotLog(Bot) : TArray<FWB_AILogEntry>();
	FString Key = FString::Printf(TEXT("%p|%d|"), Bot, Entries.Num());
	if (Entries.Num() > 0)
	{
		Key += FString::Printf(TEXT("%.3f|%s|"), Entries.Last().Time, *Entries.Last().Text);
	}
	for (EWB_AILogKind Kind : { EWB_AILogKind::Branch, EWB_AILogKind::Role, EWB_AILogKind::Draw, EWB_AILogKind::Debug })
	{
		Key += HiddenLogKinds.Contains(Kind) ? TEXT("0") : TEXT("1");
	}
	if (Key == LogKey)
	{
		return false;
	}
	LogKey = Key;
	LogItems.Reset();
	for (int32 Index = Entries.Num() - 1; Index >= 0; --Index)
	{
		if (!HiddenLogKinds.Contains(Entries[Index].Kind))
		{
			LogItems.Add(MakeShared<FWB_AILogEntry>(Entries[Index]));
		}
	}
	LogList->RequestListRefresh();
	return true;
}

FReply SWB_AIInspectorPanel::OnCopyLog()
{
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	if (Debug && SelectedBot.IsValid())
	{
		FPlatformApplicationMisc::ClipboardCopy(*Debug->ExportBotLogMarkdown(SelectedBot.Get()));
		// A short toast that fades out by itself (no OK to press).
		FWB_ToolsEditorUtils::Report(WBToolIds::AIInspector, FWB_ToolResult::Make(EWB_ToolsStatus::Success,
			FString::Printf(TEXT("Copied: decision log of %s (Markdown)."), *Debug->GetBotDisplayName(SelectedBot.Get()))), EWB_ToolChannels::Toast);
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

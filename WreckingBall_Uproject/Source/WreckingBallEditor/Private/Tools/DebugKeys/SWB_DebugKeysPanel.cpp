// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/DebugKeys/SWB_DebugKeysPanel.h"

#include "HAL/PlatformApplicationMisc.h"
#include "Misc/PackageName.h"
#include "Styling/AppStyle.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"

#define LOCTEXT_NAMESPACE "WBDebugKeysPanel"

namespace WBDebugKeysPanel
{
	const FName ColumnKey(TEXT("Key"));
	const FName ColumnDescription(TEXT("Description"));
	const FName ColumnWhere(TEXT("Where"));
	const FName ColumnConflict(TEXT("Conflict"));

	class SKeyRow : public SMultiColumnTableRow<TSharedPtr<FWB_DebugKeyEntry>>
	{
	public:
		SLATE_BEGIN_ARGS(SKeyRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, TSharedPtr<FWB_DebugKeyEntry> InItem)
		{
			Item = InItem;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Style(&FWB_ToolsStyle::Get().ListRowStyle()), OwnerTable);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
		{
			FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
			const FWB_DebugKeyEntry& Entry = *Item;
			if (Entry.bConsoleCommand && Entry.Key.IsEmpty())
			{
				// Category header of the commands: group header in the first column, its count in the second, the band along the whole row.
				if (ColumnName == ColumnKey)
				{
					return S.MakeGroupHeader(FText::FromString(Entry.Category));
				}
				return ColumnName == ColumnDescription
					? S.MakeGroupHeaderCell(S.MakeSecondaryText(FText::FromString(Entry.Description), false))
					: S.MakeGroupHeaderCell();
			}
			if (ColumnName == ColumnDescription)
			{
				return SNew(SBox).Padding(S.CellPadding())[MakeDescription()];
			}
			if (ColumnName == ColumnWhere)
			{
				return SNew(SBox).Padding(S.CellPadding())[MakeWhere()];
			}
			if (ColumnName == ColumnKey)
			{
				// Key or WB.* command in mono; a key in conflict is an error (red ring).
				const FText ToolTip = Entry.bConsoleCommand ? LOCTEXT("CopyTip", "Double-click to copy the command.") : FText::FromString(Entry.Key);
				if (!Entry.Conflict.IsEmpty())
				{
					return SNew(SBox).Padding(S.CellPadding()).ToolTipText(ToolTip)
					[
						S.MakeStatusLine(FText::FromString(Entry.Key), EWB_ToolsStatus::Error, /*bWrap=*/false)
					];
				}
				return SNew(SBox).Padding(S.CellPadding())
				[
					SNew(STextBlock).Text(FText::FromString(Entry.Key)).Font(S.MonoFont()).ToolTipText(ToolTip)
					.ColorAndOpacity(S.Color(Entry.bConsoleCommand ? &UWB_AIDebugStyleProfile::Link : &UWB_AIDebugStyleProfile::TextPrimary))
				];
			}
			const FString Text = Entry.Conflict.IsEmpty() ? FString() : TEXT("Also: ") + Entry.Conflict;
			return SNew(SBox).Padding(S.CellPadding())
			[
				SNew(STextBlock).Text(FText::FromString(Text)).ToolTipText(FText::FromString(Text)).Font(S.MonoFont(true))
				.ColorAndOpacity(S.StatusColor(EWB_ToolsStatus::Error))
			];
		}

	private:
		/** Console help is read-only (C++). A Blueprint key gets a text box that writes the node comment. */
		TSharedRef<SWidget> MakeDescription()
		{
			FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
			const FWB_DebugKeyEntry& Entry = *Item;
			if (Entry.bConsoleCommand)
			{
				if (Entry.Description.IsEmpty())
				{
					return S.MakeStatusLine(LOCTEXT("NoHelp", "(no help text in C++)"), EWB_ToolsStatus::Warning, /*bWrap=*/false);
				}
				return SNew(STextBlock).Text(FText::FromString(Entry.Description)).ToolTipText(FText::FromString(Entry.Description)).Font(S.BodyFont());
			}

			const FText Hint = Entry.CommentBoxTitle.IsEmpty()
				? LOCTEXT("HintNone", "No description: type what the key does, then Enter")
				: FText::Format(LOCTEXT("HintBox", "No description (comment box: \"{0}\"): type what the key does, then Enter"), FText::FromString(Entry.CommentBoxTitle));
			TWeakPtr<FWB_DebugKeyEntry> WeakItem = Item;
			// A key without description is a warning: amber outline around the box until a description is written.
			return SNew(SBorder)
				.Padding(S.Value(&UWB_AIDebugStyleProfile::RingWidth) * 0.5f)
				.BorderImage_Lambda([WeakItem]()
				{
					FWB_ToolsStyle& Style = FWB_ToolsStyle::Get();
					const TSharedPtr<FWB_DebugKeyEntry> Pinned = WeakItem.Pin();
					const bool bMissing = Pinned && Pinned->Description.IsEmpty();
					return Style.Rounded(FLinearColor::Transparent, Style.Value(&UWB_AIDebugStyleProfile::ControlRadius),
						bMissing ? Style.StatusColor(EWB_ToolsStatus::Warning) : FLinearColor::Transparent, bMissing ? 1.f : 0.f);
				})
				[
					SNew(SEditableTextBox)
					.Style(&S.TextBoxStyle())
					.Text(FText::FromString(Entry.Description))
					.HintText(Hint)
					.ToolTipText(LOCTEXT("DescriptionTip", "Written in the comment of the node (pinned bubble in the graph). Save the Blueprint after."))
					.OnTextCommitted_Lambda([WeakItem](const FText& NewText, ETextCommit::Type CommitType)
					{
						const TSharedPtr<FWB_DebugKeyEntry> Pinned = WeakItem.Pin();
						const FString Text = NewText.ToString().TrimStartAndEnd();
						if (!Pinned || CommitType == ETextCommit::OnCleared || Text == Pinned->Description)
						{
							return;
						}
						if (UWB_DebugKeysLibrary::SetDebugKeyDescription(Pinned->Asset, Pinned->NodeGuid, Text))
						{
							Pinned->Description = Text;
						}
					})
				];
		}

		/** Asset name, then a magnifier (select in the Content Browser) and a pencil (open the Blueprint on the node). */
		TSharedRef<SWidget> MakeWhere()
		{
			FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
			const FWB_DebugKeyEntry& Entry = *Item;
			if (Entry.bConsoleCommand)
			{
				return S.MakeSecondaryText(LOCTEXT("Console", "Console command (C++)"), false);
			}
			const FString Asset = Entry.Asset;
			const FGuid NodeGuid = Entry.NodeGuid;
			return SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("%s  (%s)"), *FPackageName::GetShortName(Asset), *Entry.Graph)))
					.ToolTipText(FText::FromString(Asset))
					.Font(S.MonoFont(true))
					.ColorAndOpacity(S.Color(&UWB_AIDebugStyleProfile::TextSecondary))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					S.MakeIconButton(FAppStyle::GetBrush(TEXT("Icons.Search")),
						FOnClicked::CreateLambda([Asset]() { UWB_DebugKeysLibrary::BrowseToDebugKey(Asset); return FReply::Handled(); }),
						LOCTEXT("BrowseTip", "Select the Blueprint in the Content Browser (Ctrl+B)."))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					S.MakeIconButton(FAppStyle::GetBrush(TEXT("Icons.Edit")),
						FOnClicked::CreateLambda([Asset, NodeGuid]() { UWB_DebugKeysLibrary::OpenDebugKey(Asset, NodeGuid); return FReply::Handled(); }),
						LOCTEXT("EditTip", "Open the Blueprint, centered on the key node."))
				];
		}

		TSharedPtr<FWB_DebugKeyEntry> Item;
	};
}

void SWB_DebugKeysPanel::Construct(const FArguments& InArgs)
{
	using namespace WBDebugKeysPanel;
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	S.Reload();
	const float Step = S.Step();

	ChildSlot
	[
		S.MakePanel(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SAssignNew(SummaryText, STextBlock).AutoWrapText(true).Font(S.BodyFont())
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step * 2.f, 0.f, 0.f, 0.f)
				[
					S.MakeButton(LOCTEXT("Refresh", "Refresh"), true,
						FOnClicked::CreateLambda([this]() { Refresh(); return FReply::Handled(); }), false,
						TOptional<FLinearColor>(), LOCTEXT("RefreshTip", "Scans the project again."))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step * 2.f, 0.f, 0.f, 0.f)
				[
					S.MakeButton(LOCTEXT("CopyMarkdown", "Copy as Markdown"), true,
						FOnClicked::CreateSP(this, &SWB_DebugKeysPanel::OnCopyMarkdown), false,
						TOptional<FLinearColor>(), LOCTEXT("CopyMarkdownTip", "Copies the list as a Markdown table, to paste it in a project doc."))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, Step * 3.f)
			[
				S.MakeSecondaryText(LOCTEXT("Help", "Type a description in the Description column and press Enter: it is written in the comment of the node. Save the Blueprint after. Magnifier: select the Blueprint. Pencil: open it on the node."))
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SSplitter)
				.Orientation(Orient_Vertical)
				+ SSplitter::Slot().Value(0.7f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
					[
						S.MakeToolSectionTitle(LOCTEXT("KeysTitle", "Debug keys (keyboard shortcuts in Blueprints)"))
					]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SAssignNew(KeyList, SListView<TSharedPtr<FWB_DebugKeyEntry>>)
						.ListItemsSource(&KeyRows)
						.OnGenerateRow(this, &SWB_DebugKeysPanel::OnGenerateRow)
						.HeaderRow
						(
							SNew(SHeaderRow)
							.Style(&S.ListHeaderStyle())
							+ S.MakeColumn(ColumnKey, LOCTEXT("ColKey", "Key"), 0.12f)
							+ S.MakeColumn(ColumnDescription, LOCTEXT("ColDescription", "Description"), 0.43f)
							+ S.MakeColumn(ColumnWhere, LOCTEXT("ColWhere", "Where (asset)"), 0.27f)
							+ S.MakeColumn(ColumnConflict, LOCTEXT("ColConflict", "Conflict"), 0.18f)
						)
					]
				]
				+ SSplitter::Slot().Value(0.3f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, Step)
					[
						S.MakeToolSectionTitle(LOCTEXT("CommandsTitle", "Debug commands by category (WB.<Category>.<Name>; double-click a command to copy it, then paste it in the console)"))
					]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SAssignNew(CommandList, SListView<TSharedPtr<FWB_DebugKeyEntry>>)
						.ListItemsSource(&CommandRows)
						.OnGenerateRow(this, &SWB_DebugKeysPanel::OnGenerateRow)
						.OnMouseButtonDoubleClick_Lambda([](TSharedPtr<FWB_DebugKeyEntry> Item)
						{
							if (!Item || Item->Key.IsEmpty())
							{
								return;
							}
							FPlatformApplicationMisc::ClipboardCopy(*Item->Key);
							FNotificationInfo Info(FText::Format(LOCTEXT("Copied", "{0} copied: paste it in the console."), FText::FromString(Item->Key)));
							Info.ExpireDuration = 2.0f;
							FSlateNotificationManager::Get().AddNotification(Info);
						})
						.HeaderRow
						(
							SNew(SHeaderRow)
							.Style(&S.ListHeaderStyle())
							+ S.MakeColumn(ColumnKey, LOCTEXT("ColCommand", "Command"), 0.25f)
							+ S.MakeColumn(ColumnDescription, LOCTEXT("ColHelp", "Help (from C++)"), 0.75f)
						)
					]
				]
			])
	];
	Refresh();
}

void SWB_DebugKeysPanel::Refresh()
{
	KeyRows.Reset();
	CommandRows.Reset();
	int32 NumConflicts = 0;
	int32 NumUndocumented = 0;
	int32 NumCommands = 0;
	TSharedPtr<FWB_DebugKeyEntry> Header;
	int32 HeaderCount = 0;
	auto CloseHeader = [&Header, &HeaderCount]()
	{
		if (Header)
		{
			Header->Description = FString::Printf(TEXT("%d command%s"), HeaderCount, HeaderCount == 1 ? TEXT("") : TEXT("s"));
		}
	};
	for (const FWB_DebugKeyEntry& Entry : UWB_DebugKeysLibrary::ScanDebugKeys())
	{
		if (Entry.bConsoleCommand)
		{
			// The commands come sorted by category: a header row (no command name) opens each category.
			if (!Header || Header->Category != Entry.Category)
			{
				CloseHeader();
				Header = MakeShared<FWB_DebugKeyEntry>();
				Header->bConsoleCommand = true;
				Header->Category = Entry.Category;
				HeaderCount = 0;
				CommandRows.Add(Header);
			}
			++HeaderCount;
			++NumCommands;
		}
		(Entry.bConsoleCommand ? CommandRows : KeyRows).Add(MakeShared<FWB_DebugKeyEntry>(Entry));
		NumConflicts += Entry.Conflict.IsEmpty() ? 0 : 1;
		NumUndocumented += !Entry.bConsoleCommand && Entry.Description.IsEmpty() ? 1 : 0;
	}
	CloseHeader();
	KeyList->RebuildList();
	CommandList->RebuildList();
	SummaryText->SetText(FText::Format(LOCTEXT("Summary", "{0} debug key(s), {1} debug command(s). {2} key(s) without description (amber), {3} in conflict (red)."),
		KeyRows.Num(), NumCommands, NumUndocumented, NumConflicts));
}

FReply SWB_DebugKeysPanel::OnCopyMarkdown()
{
	// Built from the rows, so that descriptions typed since the last scan are included.
	TArray<FWB_DebugKeyEntry> Entries;
	for (const TSharedPtr<FWB_DebugKeyEntry>& Row : KeyRows)
	{
		Entries.Add(*Row);
	}
	for (const TSharedPtr<FWB_DebugKeyEntry>& Row : CommandRows)
	{
		Entries.Add(*Row);
	}
	FPlatformApplicationMisc::ClipboardCopy(*UWB_DebugKeysLibrary::ToMarkdown(Entries));
	return FReply::Handled();
}

TSharedRef<ITableRow> SWB_DebugKeysPanel::OnGenerateRow(TSharedPtr<FWB_DebugKeyEntry> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(WBDebugKeysPanel::SKeyRow, OwnerTable, Item);
}

#undef LOCTEXT_NAMESPACE

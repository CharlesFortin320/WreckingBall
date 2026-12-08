// Fill out your copyright notice in the Description page of Project Settings.

// AI Inspector, Bot list: the mixing table of the bots and goalkeepers, with Solo / Mute and the team cards.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/AIInspector/SWB_AIInspectorPanelShared.h"

#define LOCTEXT_NAMESPACE "WBAIInspector"

void SWB_AIInspectorPanel::BuildBotList()
{
	LeftBox->ClearChildren();
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	if (!Debug)
	{
		return;
	}
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
	LeftBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[FWB_ToolsStyle::Get().MakeSectionTitle(Txt(TEXT("Bots (mixing table)")))];

	const TArray<FWB_AIInspectorGoalkeeper> Goalkeepers = UWB_AIInspectorLibrary::GetGoalkeepers();

	for (int32 Team = 0; Team < 2; ++Team)
	{
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		auto AddRow = [&](const FString& Name, const FString& FixedSummary, TWeakObjectPtr<AController> Bot)
		{
			// Solo / Mute and the selection: bots only (field bots and goalkeepers); humans are read only.
			const bool bSelected = Bot.IsValid() && SelectedBot.Get() == Bot.Get();
			const bool bSolo = Bot.IsValid() && Debug->GetSoloBot() == Bot.Get();
			const bool bMuted = Bot.IsValid() && Debug->IsBotMuted(Bot.Get());
			FOnClicked OnSolo = Act([Bot, bSolo](UWB_AIDebugSubsystem& D) { D.SetSolo(bSolo ? nullptr : Bot.Get()); });
			FOnClicked OnMute = Act([Bot, bMuted](UWB_AIDebugSubsystem& D) { D.SetBotMuted(Bot.Get(), !bMuted); });
			TSharedRef<STextBlock> Summary = SNew(STextBlock).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis);
			if (Bot.IsValid())
			{
				// The active chain moves at each decision: read at each frame, the row is not rebuilt.
				Summary->SetText(TAttribute<FText>::CreateLambda([this, Bot]() { return Txt(BotSummaries.FindRef(Bot)); }));
			}
			else
			{
				Summary->SetText(Txt(FixedSummary));
			}
			TSharedRef<SWidget> Content = SNew(SBorder)
				.BorderImage(Rounded(bSelected ? Color(&UWB_ToolsStyleProfile::ActiveBackground) : FLinearColor::Transparent, 0.f))
				.Padding(0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride(Value(&UWB_ToolsStyleProfile::ActiveStripeWidth))
						[
							SNew(SBorder).BorderImage(Rounded(bSelected ? Color(&UWB_ToolsStyleProfile::Active) : FLinearColor::Transparent, 0.f))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(Step * 2.f, Step * 2.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(Txt(Name)).Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
						]
						+ SVerticalBox::Slot().AutoHeight()[Summary]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step, 0.f)
					[
						FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("S")), Bot.IsValid(), OnSolo, bSolo, TOptional<FLinearColor>(),
							Txt(bSolo ? TEXT("Solo on this bot: click to end Solo (every bot plays again).") : TEXT("Solo: only this bot plays, every other bot is muted (paused, no decision).")))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
					[
						FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("M")), Bot.IsValid(), OnMute, bMuted, TOptional<FLinearColor>(),
							Txt(bMuted ? TEXT("Muted: click to let this bot play again.") : TEXT("Mute: this bot is paused and takes no decision; the others play.")))
					]
				];
			if (Bot.IsValid())
			{
						// Hovered row of the list: an outline in the active color (the row has no SButton fill of its own).
				TSharedPtr<SButton> RowButton;
				const TSharedRef<TWeakPtr<SButton>> RowHolder = MakeShared<TWeakPtr<SButton>>();
				Content = SAssignNew(RowButton, SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
					.OnClicked(FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnSelectBot, Bot))
					[
						SNew(SBorder).Padding(0.f)
						.BorderImage_Lambda([this, RowHolder]()
						{
							const TSharedPtr<SButton> Pinned = RowHolder->Pin();
							const bool bHovered = Pinned && (Pinned->IsHovered() || Pinned->IsPressed());
							return Rounded(FLinearColor::Transparent, 0.f, bHovered ? Color(&UWB_ToolsStyleProfile::Active) : FLinearColor::Transparent, bHovered ? 1.f : 0.f);
						})
						[
							Content
						]
					];
				*RowHolder = RowButton;
			}
			Rows->AddSlot().AutoHeight()[Content];
			Rows->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::RowSeparator), 0.f))]];
		};

		// Field bots, then the goalkeeper bot of the team.
		for (AController* Bot : Debug->GetDebugBots(Team))
		{
			const bool bKeeper = Debug->IsGoalkeeperBot(Bot);
			AddRow(bKeeper ? FString::Printf(TEXT("%s | goalkeeper"), *Debug->GetBotDisplayName(Bot)) : Debug->GetBotDisplayName(Bot), FString(), Bot);
		}
		// Humans of the field: their band, no decision.
		if (const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(UWB_AIInspectorLibrary::GetPIEWorld(), Team))
		{
			for (const FWB_FieldMemberState& State : Coordinator->GetFieldMemberStates())
			{
				if (!State.bIsBot && State.Member)
				{
					AddRow(FString::Printf(TEXT("%s | human"), *State.Member->GetName()), FString::Printf(TEXT("Band %s"), *BandLabel(State.AssignedBand)), nullptr);
				}
			}
		}
		for (const FWB_AIInspectorGoalkeeper& Goalkeeper : Goalkeepers)
		{
			if (Goalkeeper.TeamIndex == Team && Goalkeeper.Pawn && Goalkeeper.bHuman)
			{
				AddRow(TEXT("Goalkeeper | human"), TEXT("Played by a human"), nullptr);
			}
		}

		TSharedRef<SVerticalBox> TeamCard = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(Step * 3.f, Step * 2.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
				[
					SNew(SBox).WidthOverride(Step * 2.5f).HeightOverride(Step * 2.5f)[SNew(SBorder).BorderImage(Rounded(TeamColor(Team), Value(&UWB_ToolsStyleProfile::RingWidth)))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(STextBlock).Text(Txt(TeamName(Team))).Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
				]
			]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Border), 0.f))]]
			+ SVerticalBox::Slot().AutoHeight()[Rows];
		LeftBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[FWB_ToolsStyle::Get().MakeCard(TeamCard)];
	}
	LeftBox->AddSlot().AutoHeight()
	[
		SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("MixingNote", "S: Solo (every other bot muted). M: Mute (the bot is paused). Goalkeeper bots are in the list; a human is read only."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
	];
}

#undef LOCTEXT_NAMESPACE

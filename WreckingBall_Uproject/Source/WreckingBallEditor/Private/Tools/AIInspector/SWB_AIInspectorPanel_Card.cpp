// Fill out your copyright notice in the Description page of Project Settings.

// AI Inspector, Bot card: the blocks of values of the selected bot or goalkeeper.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/AIInspector/SWB_AIInspectorPanelShared.h"

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeCardBlock(const FCardBlock& Block)
{
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 2.f)
	[
		SNew(STextBlock).Text(Txt(Block.Title)).Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
	];
	Box->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Border), 0.f))]];
	for (const TPair<FString, FString>& Row : Block.Rows)
	{
		// The value is read from the cache at each frame: the card is rebuilt only when its rows change.
		const FString ValueKey = Block.Title + TEXT("|") + Row.Key;
		Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 1.5f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(Txt(Row.Key)).Font(Font(true, Value(&UWB_ToolsStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).MaxDesiredWidth(Value(&UWB_ToolsStyleProfile::CardColumnWidth) * 0.6f)
				[
					SNew(STextBlock).AutoWrapText(true).Justification(ETextJustify::Right)
					.Text_Lambda([this, ValueKey]() { return Txt(CardValues.FindRef(ValueKey)); })
					.Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("Medium"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
				]
			]
		];
	}
	return FWB_ToolsStyle::Get().MakeCard(Box);
}

void SWB_AIInspectorPanel::CollectCard(UWB_AIDebugSubsystem* Debug, AController* Bot, TArray<FCardBlock>& OutBlocks) const
{
	const FWB_AIBotCard Card = Debug->GetBotCard(Bot);
	const bool bPaused = Debug->IsBotPaused(Bot);
	const bool bMuted = Debug->IsBotMuted(Bot);
	const bool bSolo = Debug->GetSoloBot() == Bot;
	const bool bKeeper = Card.bGoalkeeper;
	if (bKeeper)
	{
		OutBlocks.Add({ TEXT("Identity"), {
			{ TEXT("Role"), TEXT("Goalkeeper") },
			{ TEXT("Intent"), Card.GoalkeeperIntent.IsEmpty() ? FString(TEXT("-")) : Card.GoalkeeperIntent },
			{ TEXT("Keeper task"), Card.KeeperTask.IsEmpty() ? FString(TEXT("-")) : Card.KeeperTask },
			{ TEXT("Goal threatened"), Card.bThreat ? TEXT("yes") : TEXT("no") },
			{ TEXT("Shield coverage"), FString::Printf(TEXT("%.0f %%%s"), Card.ShieldCoverage * 100.f, Card.bShieldCertified ? TEXT(" (certified)") : TEXT("")) } } });
		OutBlocks.Add({ TEXT("State"), {
			{ TEXT("Paused"), bMuted ? TEXT("muted") : (bPaused ? TEXT("yes") : TEXT("no")) },
			{ TEXT("Solo"), bSolo ? TEXT("yes") : TEXT("no") } } });

		// Measures of its brain, with the position of their switch (AI.Keeper.Measure.*, forced on the Switches page).
		const TArray<FWB_AIMeasureRecord> Records = Debug->GetBotMeasures(Bot);
		FCardBlock& Measures = OutBlocks.Add_GetRef({ TEXT("Measures (AI.Keeper.Measure)"), {} });
		for (const FGameplayTag& MeasureTag : { WBAITags::KeeperMeasureThreat(), WBAITags::KeeperMeasureAtPost(), WBAITags::KeeperMeasureShieldCoverage() })
		{
			FString Name = MeasureTag.ToString();
			Name.Split(TEXT("."), nullptr, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
			const FWB_AIMeasureRecord* Record = Records.FindByPredicate([&MeasureTag](const FWB_AIMeasureRecord& Entry) { return Entry.Tag == MeasureTag; });
			FString Shown = TEXT("not computed");
			if (Record)
			{
				Shown = Name == TEXT("ShieldCoverage") ? FString::Printf(TEXT("%.0f %%"), Record->Value * 100.f) : FString(Record->Value > 0.5f ? TEXT("yes") : TEXT("no"));
				if (Record->GateMode != EWB_AIGateMode::Auto)
				{
					Shown += FString::Printf(TEXT(" (%s)"), ModeLabel(Record->GateMode));
				}
			}
			Measures.Rows.Add({ Name, Shown });
		}
	}
	else
	{
		const FString Target = Card.Target ? FString::Printf(TEXT("%s | %.1f m"), *Card.Target->GetName(), Card.TargetDistance / 100.f) : FString(TEXT("-"));
		OutBlocks.Add({ TEXT("Identity"), {
			{ TEXT("Band"), BandLabel(Card.Band) },
			{ TEXT("Role / task"), Card.Task.IsEmpty() ? FString(TEXT("-")) : Card.Task },
			{ TEXT("Mode"), FString::Printf(TEXT("%s | %s"), *Card.Mode, *ZoneLabel(Card.Zone)) },
			{ TEXT("Target"), Target } } });
		OutBlocks.Add({ TEXT("State"), {
			{ TEXT("Energy"), FString::Printf(TEXT("%.0f %%"), Card.Energy * 100.f) },
			{ TEXT("Sprint allowed"), Card.bSprintAllowed ? TEXT("yes") : TEXT("no") },
			{ TEXT("ThrowContext"), Card.ThrowContext.IsEmpty() ? FString(TEXT("-")) : Card.ThrowContext },
			{ TEXT("Destruction tokens (team)"), FString::Printf(TEXT("%d / %d"), Card.TeamTokensUsed, Card.TeamTokensMax) },
			{ TEXT("Paused"), bMuted ? TEXT("muted") : (bPaused ? TEXT("yes") : TEXT("no")) },
			{ TEXT("Solo"), bSolo ? TEXT("yes") : TEXT("no") } } });

		// Measures of lot 3: last value of each, "not computed" for the ones the bot did not need yet.
		const TArray<FGameplayTag> MeasureTags = {
			WBAITags::MeasureEnemyGoalCoverage(), WBAITags::MeasureOwnGoalCoverage(), WBAITags::MeasureBlockedShotLines(), WBAITags::MeasureWallAheadRatio(),
			WBAITags::MeasureCarrierPressure(), WBAITags::MeasurePassTarget(), WBAITags::MeasureNearestEnemyDist(), WBAITags::MeasureTargetDist(),
			WBAITags::MeasureGoalDist(), WBAITags::MeasureCarrierToOwnGoalDist(), WBAITags::MeasurePathVsWall(), WBAITags::MeasureEnemyGoalSeen(),
			WBAITags::MeasurePassLineObject(), WBAITags::MeasureShieldThief() };
		const TArray<FWB_AIMeasureRecord> Records = Debug->GetBotMeasures(Bot);
		FCardBlock& Measures = OutBlocks.Add_GetRef({ TEXT("Measures (lot 3)"), {} });
		for (const FGameplayTag& MeasureTag : MeasureTags)
		{
			FString Name = MeasureTag.ToString();
			Name.Split(TEXT("."), nullptr, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
			const FWB_AIMeasureRecord* Record = Records.FindByPredicate([&MeasureTag](const FWB_AIMeasureRecord& Entry) { return Entry.Tag == MeasureTag; });
			FString Shown = TEXT("not computed");
			if (Record)
			{
				const bool bRatio = Name.EndsWith(TEXT("Coverage")) || Name.EndsWith(TEXT("Ratio"));
				const bool bDistance = Name.EndsWith(TEXT("Dist"));
				Shown = bRatio ? FString::Printf(TEXT("%.0f %%"), Record->Value * 100.f)
					: (bDistance ? (Record->Value >= 1.0e5f ? FString(TEXT("far")) : FString::Printf(TEXT("%.1f m"), Record->Value / 100.f)) : FString::SanitizeFloat(Record->Value));
				if (Record->GateMode != EWB_AIGateMode::Auto)
				{
					Shown += FString::Printf(TEXT(" (%s)"), ModeLabel(Record->GateMode));
				}
			}
			Measures.Rows.Add({ Name, Shown });
		}

		FWB_AIDrawRecord Draw;
		FCardBlock& LastDraw = OutBlocks.Add_GetRef({ TEXT("Last draw"), {} });
		if (Debug->GetBotLastDraw(Bot, Draw))
		{
			FString Name = Draw.Tag.ToString();
			Name.Split(TEXT("."), nullptr, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
			FString Weights;
			for (int32 Index = 0; Index < Draw.Weights.Num(); ++Index)
			{
				Weights += (Index > 0 ? TEXT(" / ") : TEXT("")) + FString::SanitizeFloat(Draw.Weights[Index]);
			}
			// The play time of the draw (a fixed value: the card does not move with the clock).
			LastDraw.Rows = {
				{ Name, Draw.Options.IsValidIndex(Draw.ResultIndex) ? Draw.Options[Draw.ResultIndex] : FString(TEXT("-")) },
				{ TEXT("Weights"), Weights },
				{ TEXT("Value drawn"), Draw.Rolled >= 0.f ? FString::Printf(TEXT("%.2f"), Draw.Rolled) : FString(ModeLabel(Draw.GateMode)) },
				{ TEXT("At"), FormatClock(Draw.Time) } };
		}
		else
		{
			LastDraw.Rows = { { TEXT("No draw yet"), TEXT("-") } };
		}
	}

	// 3D layers that are on: what each one has to draw for this bot, or why it draws nothing.
	FCardBlock Layers{ TEXT("3D layers (this bot)"), {} };
	for (int32 Index = 0; Index <= static_cast<int32>(WB_LastAIDebugLayer); ++Index)
	{
		const EWB_AIDebugLayer Layer = static_cast<EWB_AIDebugLayer>(Index);
		if (!Debug->IsLayerOn(Layer))
		{
			continue;
		}
		const int32 Count = Debug->GetLayerItemCount(Bot, Layer);
		Layers.Rows.Add({ UEnum::GetDisplayValueAsText(Layer).ToString(),
			Count > 0 ? FString::Printf(TEXT("%d item%s"), Count, Count == 1 ? TEXT("") : TEXT("s")) : FString::Printf(TEXT("no data: %s"), *LayerNoData(Layer, bKeeper)) });
	}
	if (Layers.Rows.Num() > 0)
	{
		OutBlocks.Add(MoveTemp(Layers));
	}
}

void SWB_AIInspectorPanel::BuildCard()
{
	RightBox->ClearChildren();
	if (CardBlocks.IsEmpty())
	{
		return;
	}
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[FWB_ToolsStyle::Get().MakeSectionTitle(Txt(bCachedGoalkeeper ? TEXT("Goalkeeper card") : TEXT("Bot card")))];
	for (const FCardBlock& Block : CardBlocks)
	{
		RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeCardBlock(Block)];
	}
}

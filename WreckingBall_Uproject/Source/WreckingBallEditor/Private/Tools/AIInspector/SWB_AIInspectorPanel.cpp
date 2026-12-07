// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"

#include "AI/Debug/WB_AIDebugStyleProfile.h"
#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/Debug/WB_AIDebugTags.h"
#include "Debug/WB_DebugTextSubsystem.h"
#include "Editor.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Kismet2/DebuggerCommands.h"
#include "Styling/StyleColors.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Styling/AppStyle.h"
#include "AI/Team/WB_TeamCoordinatorComponent.h"
#include "Ball/WB_BallPossessionSubsystem.h"
#include "Debug/WB_GameSpeedLibrary.h"
#include "Widgets/Input/SSlider.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Match/WB_TeamDefinitionData.h"
#include "Match/WB_TeamLibrary.h"
#include "Styling/CoreStyle.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "AI/Debug/WB_AIDebugPreset.h"
#include "GameplayTagsManager.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SToolTip.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "WBAIInspector"

namespace
{
	FText Txt(const FString& Text)
	{
		return FText::FromString(Text);
	}

	const TCHAR* KindLabel(EWB_AILogKind Kind)
	{
		switch (Kind)
		{
		case EWB_AILogKind::Role:  return TEXT("role");
		case EWB_AILogKind::Draw:  return TEXT("draw");
		case EWB_AILogKind::Debug: return TEXT("debug");
		default:                   return TEXT("branch");
		}
	}

	const TCHAR* TriggerLabel(EWB_AIEvalTrigger Trigger)
	{
		switch (Trigger)
		{
		case EWB_AIEvalTrigger::Event:      return TEXT("event");
		case EWB_AIEvalTrigger::LightTimer: return TEXT("light timer");
		case EWB_AIEvalTrigger::SlowTimer:  return TEXT("slow timer");
		case EWB_AIEvalTrigger::Debug:      return TEXT("debug");
		default:                            return TEXT("-");
		}
	}

	const TCHAR* ModeLabel(EWB_AIGateMode Mode)
	{
		switch (Mode)
		{
		case EWB_AIGateMode::Off:    return TEXT("Off");
		case EWB_AIGateMode::Forced: return TEXT("Forced");
		default:                     return TEXT("Auto");
		}
	}

	FString BandLabel(EWB_FieldBand Band)
	{
		switch (Band)
		{
		case EWB_FieldBand::Upper:  return TEXT("Upper");
		case EWB_FieldBand::Center: return TEXT("Center");
		case EWB_FieldBand::Lower:  return TEXT("Lower");
		default:                    return TEXT("-");
		}
	}

	FString ZoneLabel(EWB_FieldZone Zone)
	{
		switch (Zone)
		{
		case EWB_FieldZone::Allied: return TEXT("allied zone");
		case EWB_FieldZone::Enemy:  return TEXT("enemy zone");
		default:                    return TEXT("neutral");
		}
	}

	FString FormatClock(double Seconds)
	{
		const int32 Minutes = FMath::FloorToInt(Seconds / 60.0);
		return FString::Printf(TEXT("%02d:%04.1f"), Minutes, Seconds - Minutes * 60.0);
	}

	FString TeamName(int32 TeamIndex)
	{
		FWB_TeamDefinition Definition;
		const FString Name = UWB_TeamLibrary::GetTeamDefinition(TeamIndex, Definition) && !Definition.DisplayName.IsEmpty()
			? Definition.DisplayName.ToString() : FString::Printf(TEXT("Team"));
		return FString::Printf(TEXT("%s (%d)"), *Name, TeamIndex);
	}

	FLinearColor TeamColor(int32 TeamIndex)
	{
		FWB_TeamDefinition Definition;
		UWB_TeamLibrary::GetTeamDefinition(TeamIndex, Definition);
		return Definition.LabelColor;
	}

	/** What a 3D layer draws, and when it has something to draw (tooltip of the layers menu). */
	FString LayerTooltip(EWB_AIDebugLayer Layer)
	{
		switch (Layer)
		{
		case EWB_AIDebugLayer::FieldLayout:      return TEXT("Bands and team zones of the Field Layout (always there).");
		case EWB_AIDebugLayer::GoalGrid:         return TEXT("Grid of the enemy goal: green open, red covered. Drawn when the bot measures the goal coverage (near the enemy goal with the ball).");
		case EWB_AIDebugLayer::ShotLines:        return TEXT("Shot lines toward the goal: green clear, red blocked. Drawn when the carrier measures its shots.");
		case EWB_AIDebugLayer::WallFan:          return TEXT("Fan of traces ahead of the carrier (WallAheadRatio): blue clear, orange wall. Above the shot lines. Carrier only.");
		case EWB_AIDebugLayer::PathVsWall:       return TEXT("Path against the walls (PathVsWall): light blue clear, yellow wall. Drawn when the bot checks a wall on its path.");
		case EWB_AIDebugLayer::PassLine:         return TEXT("Line to the pass target: cyan clear, red blocked. Drawn when the carrier evaluates a pass.");
		case EWB_AIDebugLayer::MarkTarget:       return TEXT("Purple arrow above the heads to the chased enemy, and a ring under it. Only with a chase target (an enemy in its band).");
		case EWB_AIDebugLayer::UnbreakableWalls: return TEXT("Boxes of the walls the team knows unbreakable.");
		case EWB_AIDebugLayer::Tokens:           return TEXT("A yellow post on each holder of a destruction token of the team.");
		case EWB_AIDebugLayer::Destination:      return TEXT("The rest of the path the bot follows, and a ring with a post where it goes.");
		case EWB_AIDebugLayer::Perception:       return TEXT("Facing arrow, sight cone, and a line to each character or ball the bot sees (a point for an object).");
		default:                                 return FString();
		}
	}

	/** Why a layer that is on has nothing to draw for a bot (card of the bot). */
	FString LayerNoData(EWB_AIDebugLayer Layer, bool bGoalkeeper)
	{
		switch (Layer)
		{
		case EWB_AIDebugLayer::GoalGrid:
		case EWB_AIDebugLayer::ShotLines:
		case EWB_AIDebugLayer::WallFan:
		case EWB_AIDebugLayer::PathVsWall:
		case EWB_AIDebugLayer::PassLine:
			if (bGoalkeeper)
			{
				return TEXT("the goalkeeper brain does not take this measure");
			}
			break;
		default:
			break;
		}
		switch (Layer)
		{
		case EWB_AIDebugLayer::GoalGrid:         return TEXT("goal coverage not measured yet (near the enemy goal with the ball)");
		case EWB_AIDebugLayer::ShotLines:        return TEXT("shot lines not measured yet (carrier in shooting range)");
		case EWB_AIDebugLayer::WallFan:          return TEXT("only the carrier measures the walls ahead");
		case EWB_AIDebugLayer::PathVsWall:       return TEXT("no wall checked on its path yet");
		case EWB_AIDebugLayer::PassLine:         return TEXT("no pass evaluated yet (carrier looking for a teammate)");
		case EWB_AIDebugLayer::MarkTarget:       return TEXT("no chase target (no enemy in its band)");
		case EWB_AIDebugLayer::UnbreakableWalls: return TEXT("the team knows no unbreakable wall");
		case EWB_AIDebugLayer::Tokens:           return TEXT("no destruction token held in its team");
		case EWB_AIDebugLayer::Destination:      return TEXT("no path followed right now");
		default:                                 return TEXT("nothing to draw");
		}
	}

	/** What writes on an overhead channel and where its source is turned on. */
	FString OverheadTooltip(const FString& Channel)
	{
		if (Channel == TEXT("AILabel"))    return TEXT("Name and active branch of the bots. Source: AI Inspector > Labels (Focus or All).");
		if (Channel == TEXT("Role"))       return TEXT("Band and task of each field member. Source: bDrawRoleDebug in the Soccer AI Profile.");
		if (Channel == TEXT("Band"))       return TEXT("Band of each character. Source: console WB.FieldLayout.Debug 1, or the FieldLayout 3D layer.");
		if (Channel == TEXT("Brain"))      return TEXT("Intent of the soccer AI brain. Source: bDrawDebug in the Soccer AI Profile.");
		if (Channel == TEXT("Goalkeeper")) return TEXT("Goalkeeper task and candidate scores. Source: bDrawGoalkeeperDebug in the Soccer AI Profile.");
		if (Channel == TEXT("State"))      return TEXT("Gameplay state of the character. Source: bDebugShowState on its Player State Component.");
		return Channel;
	}
}

// ---- Construction ----

void SWB_AIInspectorPanel::Construct(const FArguments& InArgs)
{
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	UWB_AIDebugStyleProfile* LoadedStyle = Settings->AIDebugStyle.LoadSynchronous();
	if (!LoadedStyle)
	{
		// No silent fallback: the panel says it (see BuildToolbar) and the log warns; the class values are the charter of the design.
		UE_LOG(LogTemp, Warning, TEXT("AI Inspector: AI Debug Style is not set (Project Settings > Editor > WB Tools > AI Inspector). The class values are used."));
		LoadedStyle = GetMutableDefault<UWB_AIDebugStyleProfile>();
	}
	Style.Reset(LoadedStyle);
	Page = GetDefault<UWB_ToolsUserSettings>()->DefaultAIInspectorPage;

	Listener.Reset(NewObject<UWB_AIInspectorListener>());
	TWeakPtr<SWB_AIInspectorPanel> WeakThis = SharedThis(this);
	Listener->OnChanged = [WeakThis]()
	{
		if (TSharedPtr<SWB_AIInspectorPanel> Pinned = WeakThis.Pin())
		{
			Pinned->bEventDirty = true;
		}
	};

	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Background), 0.f))
		.Padding(0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(ToolbarBox, SVerticalBox)
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(Step * 4.f, Step * 4.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 4.f, 0.f)
				[
					SNew(SBox).WidthOverride(Value(&UWB_AIDebugStyleProfile::BotListWidth))
					[
						SNew(SScrollBox) + SScrollBox::Slot()[SAssignNew(LeftBox, SVerticalBox)]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, Step * 4.f, 0.f)
				[
					SNew(SScrollBox) + SScrollBox::Slot()[SAssignNew(CenterBox, SVerticalBox)]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(Value(&UWB_AIDebugStyleProfile::CardColumnWidth))
					[
						SNew(SScrollBox) + SScrollBox::Slot()[SAssignNew(RightBox, SVerticalBox)]
					]
				]
			]
		]
	];

	// Dirty check of the delegates (technical cadence, a tenth of a second); the slow refresh of the moving values follows the settings.
	RegisterActiveTimer(0.1f, FWidgetActiveTimerDelegate::CreateSP(this, &SWB_AIInspectorPanel::OnRefreshTimer));
	Refresh(true);
}

SWB_AIInspectorPanel::~SWB_AIInspectorPanel()
{
	if (Listener.IsValid())
	{
		Listener->Unbind();
		Listener->OnChanged = nullptr;
	}
}

EActiveTimerReturnType SWB_AIInspectorPanel::OnRefreshTimer(double InCurrentTime, float InDeltaTime)
{
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	const bool bInPIE = Debug != nullptr;
	if (bInPIE != bWasInPIE || Listener->GetBound() != Debug)
	{
		Listener->Bind(Debug);
		bWasInPIE = bInPIE;
		SelectedBot.Reset();
		bDirty = true;
	}
	const double Interval = GetDefault<UWB_ToolsDeveloperSettings>()->AIInspectorRefreshInterval;
	const bool bCheck = bDirty || (bInPIE && InCurrentTime >= NextSlowRefresh) || (bEventDirty && InCurrentTime >= NextEventRefresh);
	if (bCheck)
	{
		// A click rebuilds every section; an event or the slow refresh rebuilds only the sections whose signature changed.
		const bool bForce = bDirty;
		bDirty = false;
		bEventDirty = false;
		NextEventRefresh = InCurrentTime + Interval;
		NextSlowRefresh = InCurrentTime + Interval;
		Refresh(bForce);
	}
	return EActiveTimerReturnType::Continue;
}

void SWB_AIInspectorPanel::Refresh(bool bForce)
{
	// The selection lives in the runtime (camera Selected bot, labels, layers, God View click): the first bot by default.
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	SelectedBot.Reset();
	if (Debug)
	{
		if (!Debug->GetSelectedBot())
		{
			const TArray<AController*> AllBots = Debug->GetDebugBots(-1);
			if (AllBots.Num() > 0)
			{
				Debug->SetSelectedBot(AllBots[0]);
			}
		}
		SelectedBot = Debug->GetSelectedBot();
	}
	UpdateCache(Debug);

	bool bChanged = false;
	FString Key = MakeToolbarKey(Debug);
	if (bForce || Key != ToolbarSignature)
	{
		ToolbarSignature = MoveTemp(Key);
		BuildToolbar();
		bChanged = true;
	}
	Key = MakeBotListKey(Debug);
	if (bForce || Key != BotListSignature)
	{
		BotListSignature = MoveTemp(Key);
		BuildBotList();
		bChanged = true;
	}
	Key = MakeCenterKey(Debug);
	// A value being typed in the Switches or Tests page keeps its field: the page waits for the end of the input.
	if ((bForce || Key != CenterSignature) && (Page == EWB_AIInspectorPage::Ladder || !CenterBox->HasFocusedDescendants()))
	{
		CenterSignature = MoveTemp(Key);
		BuildCenter();
		bChanged = true;
	}
	Key = MakeCardKey();
	if (bForce || Key != CardSignature)
	{
		CardSignature = MoveTemp(Key);
		BuildCard();
		bChanged = true;
	}
	bChanged |= UpdateLadder();
	bChanged |= UpdateLog();
	if (bChanged)
	{
		// The timer runs after the layout pass of this frame: without a prepass, the new widgets would be painted once with no size
		// (every text piled up at the top left, no background), the flicker seen in PIE.
		SlatePrepass(GetPrepassLayoutScaleMultiplier());
	}
}

void SWB_AIInspectorPanel::UpdateCache(UWB_AIDebugSubsystem* Debug)
{
	AController* Bot = SelectedBot.Get();
	CachedSnapshot = Debug && Bot ? Debug->GetBotSnapshot(Bot) : FWB_AIDecisionSnapshot();
	bCachedGoalkeeper = Debug && Bot && Debug->IsGoalkeeperBot(Bot);
	BotSummaries.Reset();
	if (Debug)
	{
		for (AController* Each : Debug->GetDebugBots(-1))
		{
			const FWB_AIDecisionSnapshot Snapshot = Debug->GetBotSnapshot(Each);
			FString Summary = Snapshot.ActiveChain.IsEmpty() ? FString(TEXT("-")) : Snapshot.ActiveChain;
			if (Debug->IsBotMuted(Each))
			{
				Summary += TEXT(" | muted");
			}
			else if (Debug->IsBotPaused(Each))
			{
				Summary += TEXT(" | paused");
			}
			BotSummaries.Add(Each, Summary);
		}
	}
	CardBlocks.Reset();
	CardValues.Reset();
	if (Debug && Bot)
	{
		CollectCard(Debug, Bot, CardBlocks);
		for (const FCardBlock& Block : CardBlocks)
		{
			for (const TPair<FString, FString>& Row : Block.Rows)
			{
				CardValues.Add(Block.Title + TEXT("|") + Row.Key, Row.Value);
			}
		}
	}
}

FString SWB_AIInspectorPanel::MakeToolbarKey(UWB_AIDebugSubsystem* Debug) const
{
	FString Key = FString::Printf(TEXT("%d|%d%d%d%d|%d|"), Debug ? 1 : 0, static_cast<int32>(Page), bShowOverrides, bShowLayers, bShowOverhead,
		GetDefault<UWB_ToolsDeveloperSettings>()->AIDebugStyle.Get() ? 1 : 0);
	Key += GetDefault<UWB_ToolsUserSettings>()->HiddenOverheadChannels.ToStringSimple();
	if (UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld(); World && bShowOverhead)
	{
		for (const FGameplayTag& Channel : UWB_DebugTextSubsystem::GetOverheadChannels())
		{
			Key += UWB_DebugTextSubsystem::IsOverheadChannelActive(World, Channel) ? TEXT("1") : TEXT("0");
		}
	}
	if (!Debug)
	{
		return Key;
	}
	AController* Bot = SelectedBot.Get();
	bool bAllPaused = true;
	bool bAnyPaused = false;
	const TArray<AController*> AllBots = Debug->GetDebugBots(-1);
	for (AController* Each : AllBots)
	{
		bAllPaused &= Debug->IsBotPaused(Each);
		bAnyPaused |= Debug->IsBotPaused(Each);
	}
	Key += FString::Printf(TEXT("|%p|%d|%d%d%d|%d|%d|%d|%d|"), Bot, AllBots.Num(), bAllPaused, bAnyPaused, Bot && Debug->IsBotPaused(Bot),
		static_cast<int32>(Debug->GetDebugCamera()), Debug->IsGodViewOrthographic(), static_cast<int32>(Debug->GetLabelMode()), Debug->AreLayersForAllBots());
	for (int32 Index = 0; Index <= static_cast<int32>(WB_LastAIDebugLayer); ++Index)
	{
		Key += Debug->IsLayerOn(static_cast<EWB_AIDebugLayer>(Index)) ? TEXT("1") : TEXT("0");
	}
	for (int32 Player = 1; Player <= 4; ++Player)
	{
		Key += Debug->GetHumanPlayerPawn(Player) ? TEXT("P") : TEXT("-");
	}
	Key += FString::Join(Debug->GetActiveDebugSettings(), TEXT(";"));
	return Key;
}

FString SWB_AIInspectorPanel::MakeBotListKey(UWB_AIDebugSubsystem* Debug) const
{
	if (!Debug)
	{
		return TEXT("-");
	}
	FString Key = FString::Printf(TEXT("%p|%p|"), SelectedBot.Get(), Debug->GetSoloBot());
	for (AController* Bot : Debug->GetDebugBots(-1))
	{
		Key += FString::Printf(TEXT("%p%d;"), Bot, Debug->IsBotMuted(Bot));
	}
	for (int32 Team = 0; Team < 2; ++Team)
	{
		if (const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(UWB_AIInspectorLibrary::GetPIEWorld(), Team))
		{
			for (const FWB_FieldMemberState& State : Coordinator->GetFieldMemberStates())
			{
				if (!State.bIsBot && State.Member)
				{
					Key += FString::Printf(TEXT("%s%d;"), *State.Member->GetName(), static_cast<int32>(State.AssignedBand));
				}
			}
		}
	}
	for (const FWB_AIInspectorGoalkeeper& Goalkeeper : UWB_AIInspectorLibrary::GetGoalkeepers())
	{
		Key += FString::Printf(TEXT("G%d%d;"), Goalkeeper.TeamIndex, Goalkeeper.bHuman);
	}
	return Key;
}

FString SWB_AIInspectorPanel::MakeCenterKey(UWB_AIDebugSubsystem* Debug) const
{
	FString Key = FString::Printf(TEXT("%d|%d|%p|%d|"), static_cast<int32>(Page), Debug ? 1 : 0, SelectedBot.Get(), static_cast<int32>(GateScope));
	if (!Debug)
	{
		return Key;
	}
	switch (Page)
	{
	case EWB_AIInspectorPage::Ladder:
		// The rows stay while the ladder keeps its branches: their status, reason and switch are read by the rows themselves.
		Key += bCachedGoalkeeper ? TEXT("GK|") : TEXT("F|");
		for (const FWB_AIBranchState& Branch : CachedSnapshot.RootBranches)
		{
			Key += Branch.Label + Branch.Tag.ToString() + TEXT(";");
		}
		for (EWB_AILogKind Kind : { EWB_AILogKind::Branch, EWB_AILogKind::Role, EWB_AILogKind::Draw, EWB_AILogKind::Debug })
		{
			Key += HiddenLogKinds.Contains(Kind) ? TEXT("0") : TEXT("1");
		}
		break;
	case EWB_AIInspectorPage::Switches:
		Key += FString::Join(Debug->GetActiveDebugSettings(), TEXT(";"));
		break;
	default:
		Key += FString::Printf(TEXT("%s|%d|%d|"), *LastMessage, Debug->GetSeed(), Debug->IsFreeBallClickArmed());
		Key += FString::Join(UWB_AIInspectorLibrary::GetPresetNames(), TEXT(";"));
		break;
	}
	return Key;
}

FString SWB_AIInspectorPanel::MakeCardKey() const
{
	FString Key = FString::Printf(TEXT("%p|"), SelectedBot.Get());
	for (const FCardBlock& Block : CardBlocks)
	{
		Key += Block.Title + TEXT(":");
		for (const TPair<FString, FString>& Row : Block.Rows)
		{
			Key += Row.Key + TEXT(";");
		}
	}
	return Key;
}

// ---- Style ----

FLinearColor SWB_AIInspectorPanel::Color(FLinearColor UWB_AIDebugStyleProfile::* Member) const
{
	return Style.IsValid() ? Style.Get()->*Member : FLinearColor::White;
}

float SWB_AIInspectorPanel::Value(float UWB_AIDebugStyleProfile::* Member) const
{
	return Style.IsValid() ? Style.Get()->*Member : 0.f;
}

FSlateFontInfo SWB_AIInspectorPanel::Font(bool bMono, float PixelSize, FName Typeface) const
{
	const int32 Size = FMath::Max(6, FMath::RoundToInt(PixelSize * Value(&UWB_AIDebugStyleProfile::PixelToFontSize)));
	UObject* FontObject = Style.IsValid() ? (bMono ? Style->MonoFont : Style->TextFont).LoadSynchronous() : nullptr;
	if (FontObject)
	{
		return FSlateFontInfo(FontObject, Size, Typeface);
	}
	if (bMono)
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Mono"), Size);
	}
	return FCoreStyle::GetDefaultFontStyle(Typeface == TEXT("Regular") || Typeface == TEXT("Medium") ? TEXT("Regular") : TEXT("Bold"), Size);
}

const FSlateBrush* SWB_AIInspectorPanel::Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
{
	const FString Key = FString::Printf(TEXT("%s|%.1f|%s|%.1f"), *Fill.ToString(), Radius, *Outline.ToString(), OutlineWidth);
	if (const TSharedPtr<FSlateBrush>* Found = Brushes.Find(Key))
	{
		return Found->Get();
	}
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateRoundedBoxBrush>(Fill, Radius, Outline, OutlineWidth);
	Brushes.Add(Key, Brush);
	return Brush.Get();
}

const FSlateBrush* SWB_AIInspectorPanel::StatusBrush(EWB_AIBranchStatus Status, float Size)
{
	const float Radius = Size * 0.5f;
	switch (Status)
	{
	case EWB_AIBranchStatus::Active:
		return Rounded(Color(&UWB_AIDebugStyleProfile::Active), Radius);
	case EWB_AIBranchStatus::Cut:
		// Square with small corners: readable without the color.
		return Rounded(Color(&UWB_AIDebugStyleProfile::Cut), Value(&UWB_AIDebugStyleProfile::RingWidth));
	case EWB_AIBranchStatus::ConditionFalse:
		return Rounded(FLinearColor::Transparent, Radius, Color(&UWB_AIDebugStyleProfile::ConditionFalse), Value(&UWB_AIDebugStyleProfile::RingWidth));
	default:
		return Rounded(Color(&UWB_AIDebugStyleProfile::NotEvaluated), Radius);
	}
}

const FSlateBrush* SWB_AIInspectorPanel::StrikeBrush()
{
	const FString Key = TEXT("Strike");
	if (const TSharedPtr<FSlateBrush>* Found = Brushes.Find(Key))
	{
		return Found->Get();
	}
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
	Brush->DrawAs = ESlateBrushDrawType::Image;
	Brush->ImageSize = FVector2D(Value(&UWB_AIDebugStyleProfile::RingWidth), Value(&UWB_AIDebugStyleProfile::RingWidth));
	Brush->TintColor = Color(&UWB_AIDebugStyleProfile::Cut);
	Brushes.Add(Key, Brush);
	return Brush.Get();
}

// ---- Pieces ----

float SWB_AIInspectorPanel::WrapWidth(const TSharedPtr<SVerticalBox>& Column, float Reserved) const
{
	// Width of the column at the last frame, minus what sits beside the wrap box: a new wrap box keeps the layout of the previous one
	// (with an allotted size it has no width on its first frame and puts every item on its own line).
	const float Width = Column.IsValid() ? static_cast<float>(Column->GetCachedGeometry().GetLocalSize().X) : 0.f;
	return FMath::Max(Width - Reserved, 1.f);
}

const FWB_AIBranchState* SWB_AIInspectorPanel::CachedBranch(int32 Index) const
{
	return CachedSnapshot.RootBranches.IsValidIndex(Index) ? &CachedSnapshot.RootBranches[Index] : nullptr;
}

EWB_AIBranchStatus SWB_AIInspectorPanel::CachedStatus(int32 Index) const
{
	const FWB_AIBranchState* Branch = CachedBranch(Index);
	return Branch ? Branch->Status : EWB_AIBranchStatus::NotEvaluated;
}

int32 SWB_AIInspectorPanel::ActiveRootIndex() const
{
	return CachedSnapshot.RootBranches.IndexOfByPredicate([](const FWB_AIBranchState& Branch) { return Branch.Status == EWB_AIBranchStatus::Active; });
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeSectionTitle(const FString& Title)
{
	return SNew(STextBlock)
		.Text(Txt(Title.ToUpper()))
		.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SectionSize), TEXT("SemiBold")))
		.ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary));
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeCardFrame(TSharedRef<SWidget> Content)
{
	return SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Surface), Value(&UWB_AIDebugStyleProfile::CardRadius), Color(&UWB_AIDebugStyleProfile::Border), 1.f))
		.Padding(0.f)
		[
			Content
		];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeButton(const FString& Label, bool bEnabled, FOnClicked OnClicked, bool bChosen, TOptional<FLinearColor> TextColor,
	const FString& ToolTip)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	TSharedPtr<SButton> Button;
	// Filled once the button exists: the content is built before SAssignNew assigns Button, a direct capture would stay empty (no hover shown).
	const TSharedRef<TWeakPtr<SButton>> ButtonHolder = MakeShared<TWeakPtr<SButton>>();
	TSharedRef<SWidget> Result = SNew(SBox)
		.MinDesiredHeight(Value(&UWB_AIDebugStyleProfile::MinClickHeight))
		.ToolTipText(ToolTip.IsEmpty() ? FText::GetEmpty() : Txt(ToolTip))
		[
			SAssignNew(Button, SButton)
			.IsEnabled(bEnabled)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked(OnClicked)
			.ContentPadding(0.f)
			[
				SNew(SBorder)
				.BorderImage_Lambda([this, bChosen, ButtonHolder]()
				{
					// Hovered: lighter fill and an outline in the active color, so the pointer shows which button it is on. Pressed: dark active fill.
					const TSharedPtr<SButton> Pinned = ButtonHolder->Pin();
					const bool bLive = Pinned && Pinned->IsEnabled();
					const bool bPressed = bLive && Pinned->IsPressed();
					const bool bHovered = bLive && Pinned->IsHovered();
					const FLinearColor Fill = bPressed ? Color(&UWB_AIDebugStyleProfile::ActiveBackground)
						: bChosen ? Color(&UWB_AIDebugStyleProfile::Active)
						: (bHovered ? Color(&UWB_AIDebugStyleProfile::ControlBorder) : Color(&UWB_AIDebugStyleProfile::SurfaceRaised));
					return Rounded(Fill, Value(&UWB_AIDebugStyleProfile::ControlRadius),
						(bHovered || bPressed) ? Color(&UWB_AIDebugStyleProfile::Active) : Color(&UWB_AIDebugStyleProfile::ControlBorder), bPressed ? 2.f : 1.f);
				})
				.Padding(Step * 3.f, Step * 1.5f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(Txt(Label))
					.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize), bChosen ? TEXT("SemiBold") : TEXT("Regular")))
					.ColorAndOpacity_Lambda([this, bChosen, bEnabled, TextColor, ButtonHolder]() -> FSlateColor
					{
						// On the dark pressed fill, a chosen button keeps a light text.
						const TSharedPtr<SButton> Pinned = ButtonHolder->Pin();
						const bool bPressed = Pinned && Pinned->IsEnabled() && Pinned->IsPressed();
						return (bChosen && !bPressed) ? Color(&UWB_AIDebugStyleProfile::TextOnColor)
							: (!bEnabled ? Color(&UWB_AIDebugStyleProfile::TextDim) : TextColor.Get(Color(&UWB_AIDebugStyleProfile::TextPrimary)));
					})
				]
			]
		];
	*ButtonHolder = Button;
	return Result;
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeStateShape(TAttribute<EWB_AIBranchStatus> Status, float Size)
{
	return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
	[
		SNew(SBorder).BorderImage_Lambda([this, Status, Size]() { return StatusBrush(Status.Get(), Size); })
	];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeSwitch(TAttribute<EWB_AIGateMode> Mode, const FGameplayTag& GateTag)
{
	if (!GateTag.IsValid())
	{
		// No switch on this branch (the goalkeeper brain has none yet).
		return SNullWidget::NullWidget;
	}
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	const TArray<TPair<EWB_AIGateMode, FLinearColor>> Positions = {
		{ EWB_AIGateMode::Auto, Color(&UWB_AIDebugStyleProfile::ConditionFalse) },
		{ EWB_AIGateMode::Off, Color(&UWB_AIDebugStyleProfile::Cut) },
		{ EWB_AIGateMode::Forced, Color(&UWB_AIDebugStyleProfile::Active) } };
	for (const TPair<EWB_AIGateMode, FLinearColor>& Position : Positions)
	{
		const EWB_AIGateMode NewMode = Position.Key;
		const FLinearColor Fill = Position.Value;
		TSharedPtr<SButton> PositionButton;
		const TSharedRef<TWeakPtr<SButton>> ButtonHolder = MakeShared<TWeakPtr<SButton>>();
		Box->AddSlot().AutoWidth()
		[
			SAssignNew(PositionButton, SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(0.f)
			// A switch acts at the scope chosen in the panel; without a selected bot, only the All scope can act.
			.IsEnabled_Lambda([this]() { return GateScope == EWB_AIGateScope::All || SelectedBot.IsValid(); })
			.OnClicked_Lambda([this, GateTag, NewMode]()
			{
				ApplyGate(GateTag, NewMode);
				return FReply::Handled();
			})
			[
				SNew(SBorder)
				.BorderImage_Lambda([this, Mode, NewMode, Fill, ButtonHolder]()
				{
					// Hovered or pressed: an outline in the active color (pressed: the fill too, when this position is not the current one).
					const TSharedPtr<SButton> Pinned = ButtonHolder->Pin();
					const bool bLive = Pinned && Pinned->IsEnabled();
					const bool bPressed = bLive && Pinned->IsPressed();
					const bool bHovered = bLive && Pinned->IsHovered();
					const bool bCurrent = Mode.Get() == NewMode;
					const FLinearColor BrushFill = bCurrent ? Fill : (bPressed ? Color(&UWB_AIDebugStyleProfile::ActiveBackground)
						: (bHovered ? Color(&UWB_AIDebugStyleProfile::ControlBorder) : FLinearColor::Transparent));
					return Rounded(BrushFill, 0.f, (bHovered || bPressed) ? Color(&UWB_AIDebugStyleProfile::Active) : FLinearColor::Transparent, (bHovered || bPressed) ? 1.f : 0.f);
				})
				.Padding(Step * 2.f, Step)
				[
					SNew(STextBlock)
					.Text(Txt(ModeLabel(NewMode)))
					.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SectionSize)))
					.ColorAndOpacity_Lambda([this, Mode, NewMode]() -> FSlateColor
					{
						return Mode.Get() == NewMode ? Color(&UWB_AIDebugStyleProfile::TextOnColor) : Color(&UWB_AIDebugStyleProfile::TextSecondary);
					})
				]
			]
		];
		*ButtonHolder = PositionButton;
	}
	return SNew(SBorder)
		.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_AIDebugStyleProfile::ControlRadius), Color(&UWB_AIDebugStyleProfile::ControlBorder), 1.f))
		.Padding(0.f)
		.ToolTipText_Lambda([this, GateTag]() { return Txt(FString::Printf(TEXT("%s | scope: %s"), *GateTag.ToString(), *UEnum::GetDisplayValueAsText(GateScope).ToString())); })
		[
			Box
		];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeScopeSelector()
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("Scope", "Switch scope")).Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
	const TArray<TPair<EWB_AIGateScope, FString>> Scopes = {
		{ EWB_AIGateScope::Bot, TEXT("Selected bot") }, { EWB_AIGateScope::Team, TEXT("Its team") }, { EWB_AIGateScope::All, TEXT("All bots") } };
	for (const TPair<EWB_AIGateScope, FString>& Entry : Scopes)
	{
		const EWB_AIGateScope Scope = Entry.Key;
		Box->AddSlot().AutoWidth()
		[
			MakeButton(Entry.Value, true, FOnClicked::CreateLambda([this, Scope]()
			{
				GateScope = Scope;
				bDirty = true;
				return FReply::Handled();
			}), GateScope == Scope)
		];
	}
	return Box;
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeHover(int32 Index)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	const FWB_AIBranchState* Branch = CachedBranch(Index);
	const FString Settings = bCachedGoalkeeper ? TEXT("Settings: DA_SoccerAIProfile > Goalkeeper") : TEXT("Settings: DA_SoccerAIProfile > FieldPlayer");
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
	[
		SNew(STextBlock).Text(Txt(FString::Printf(TEXT("HOVER  %d %s"), Index + 1, Branch ? *Branch->Label : TEXT(""))))
		.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SectionSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];
	// Conditions: rebuilt by UpdateLadder only when they change, so the hover stays open.
	Box->AddSlot().AutoHeight()[ConditionBoxes[Index].ToSharedRef()];
	Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
	[
		SNew(STextBlock).AutoWrapText(true).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
		.Text_Lambda([this, Index]()
		{
			const FWB_AIBranchState* Current = CachedBranch(Index);
			return Txt(Current && !Current->Reason.IsEmpty() ? FString::Printf(TEXT("Why: %s"), *Current->Reason) : FString());
		})
	];
	Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
	[
		SNew(STextBlock).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		.Text_Lambda([this, Index]()
		{
			const FWB_AIBranchState* Current = CachedBranch(Index);
			const UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
			const double Age = World && Current && Current->EvalTime > 0.0 ? World->GetTimeSeconds() - Current->EvalTime : 0.0;
			return Txt(FString::Printf(TEXT("Last evaluation: %s, %.1f s ago"), TriggerLabel(CachedSnapshot.Trigger), Age));
		})
	];
	Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
	[
		SNew(STextBlock).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		.Text_Lambda([this, Index]()
		{
			const FWB_AIBranchState* Current = CachedBranch(Index);
			return Txt(Current && Current->Tag.IsValid() ? FString::Printf(TEXT("Gate: %s | %s"), *Current->Tag.ToString(), ModeLabel(Current->GateMode))
				: FString(TEXT("Gate: none (no switch on this branch)")));
		})
	];
	Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
	[
		SNew(STextBlock).Text(Txt(Settings)).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];
	return SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::SurfaceRaised), Value(&UWB_AIDebugStyleProfile::CardRadius), Color(&UWB_AIDebugStyleProfile::Active), 1.f))
		.Padding(Step * 3.5f, Step * 3.f)
		[
			SNew(SBox).MaxDesiredWidth(Value(&UWB_AIDebugStyleProfile::CardColumnWidth) * 1.5f)[Box]
		];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeLadderRow(int32 Index)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const FWB_AIBranchState* Initial = CachedBranch(Index);
	const FString Label = Initial ? Initial->Label : FString();
	const FGameplayTag GateTag = Initial ? Initial->Tag : FGameplayTag();
	ConditionBoxes.Add(SNew(SVerticalBox));
	ConditionKeys.Add(TEXT("-"));
	ExpandBoxes.Add(SNew(SVerticalBox));

	// The row stays while the ladder keeps its branches: status, reason and switch are read from the cache at each frame.
	TSharedRef<SVerticalBox> Row = SNew(SVerticalBox);
	Row->AddSlot().AutoHeight()
	[
		SNew(SBorder)
		.BorderImage_Lambda([this, Index]()
		{
			return Rounded(CachedStatus(Index) == EWB_AIBranchStatus::Active ? Color(&UWB_AIDebugStyleProfile::ActiveBackground) : FLinearColor::Transparent, 0.f);
		})
		.Padding(0.f)
		.ToolTip(SNew(SToolTip).BorderImage(Rounded(FLinearColor::Transparent, 0.f))[MakeHover(Index)])
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(Value(&UWB_AIDebugStyleProfile::ActiveStripeWidth))
				[
					SNew(SBorder).BorderImage_Lambda([this, Index]()
					{
						return Rounded(CachedStatus(Index) == EWB_AIBranchStatus::Active ? Color(&UWB_AIDebugStyleProfile::Active) : FLinearColor::Transparent, 0.f);
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(Value(&UWB_AIDebugStyleProfile::LadderRowPaddingH) - Value(&UWB_AIDebugStyleProfile::ActiveStripeWidth),
				Value(&UWB_AIDebugStyleProfile::LadderRowPaddingV))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 3.f, 0.f)
				[
					SNew(SBox).WidthOverride(Step * 6.f)
					[
						SNew(STextBlock).Text(Txt(FString::FromInt(Index + 1))).Justification(ETextJustify::Right)
						.Font(Font(true, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextDim))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 3.f, 0.f)
				[
					MakeStateShape(TAttribute<EWB_AIBranchStatus>::CreateLambda([this, Index]() { return CachedStatus(Index); }), Value(&UWB_AIDebugStyleProfile::StateShapeSize))
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(Txt(Label))
						.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold")))
						.ColorAndOpacity_Lambda([this, Index]() -> FSlateColor
						{
							switch (CachedStatus(Index))
							{
							case EWB_AIBranchStatus::Active:       return FLinearColor::White;
							case EWB_AIBranchStatus::Cut:          return Color(&UWB_AIDebugStyleProfile::Cut);
							case EWB_AIBranchStatus::NotEvaluated: return Color(&UWB_AIDebugStyleProfile::TextDim);
							default:                               return Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle);
							}
						})
						.StrikeBrush_Lambda([this, Index]() { return CachedStatus(Index) == EWB_AIBranchStatus::Cut ? StrikeBrush() : nullptr; })
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
					[
						// One line: the row keeps its height; the whole reason is in the hover.
						SNew(STextBlock)
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
						.Text_Lambda([this, Index]()
						{
							const FWB_AIBranchState* Current = CachedBranch(Index);
							return Txt(Current && !Current->Reason.IsEmpty() ? Current->Reason : FString(TEXT(" ")));
						})
						.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeSwitch(TAttribute<EWB_AIGateMode>::CreateLambda([this, Index]()
					{
						const FWB_AIBranchState* Current = CachedBranch(Index);
						return Current ? Current->GateMode : EWB_AIGateMode::Auto;
					}), GateTag)
				]
			]
		]
	];

	// Only the active branch unfolds, down to the final decision, in a box of fixed height: the ladder keeps its size.
	Row->AddSlot().AutoHeight()
	[
		SNew(SBox)
		.HeightOverride(Value(&UWB_AIDebugStyleProfile::LadderExpandHeight))
		.Visibility_Lambda([this, Index]() { return ActiveRootIndex() == Index ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBorder)
			.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::ActiveBackground), 0.f))
			.Padding(Step * 18.5f, Step, Step * 4.f, Step * 2.f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[ExpandBoxes.Last().ToSharedRef()]
			]
		]
	];
	Row->AddSlot().AutoHeight()
	[
		SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::RowSeparator), 0.f))]
	];
	return Row;
}

bool SWB_AIInspectorPanel::UpdateLadder()
{
	bool bChanged = false;
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	for (int32 Index = 0; Index < ConditionBoxes.Num(); ++Index)
	{
		const FWB_AIBranchState* Branch = CachedBranch(Index);
		FString Key;
		if (Branch)
		{
			for (const FWB_AIConditionReport& Condition : Branch->Conditions)
			{
				Key += FString::Printf(TEXT("%s|%d|%s;"), *Condition.Label, Condition.bPassed, *Condition.ReadValue);
			}
		}
		if (Key == ConditionKeys[Index])
		{
			continue;
		}
		ConditionKeys[Index] = Key;
		bChanged = true;
		const TSharedPtr<SVerticalBox>& Box = ConditionBoxes[Index];
		Box->ClearChildren();
		if (!Branch || Branch->Conditions.IsEmpty())
		{
			Box->AddSlot().AutoHeight()
			[
				SNew(STextBlock).Text(LOCTEXT("NoCondition", "No condition: runs when every branch before it fails.")).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle))
			];
			continue;
		}
		for (const FWB_AIConditionReport& Condition : Branch->Conditions)
		{
			Box->AddSlot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(Txt(FString::Printf(TEXT("%s %s (read: %s)"), Condition.bPassed ? TEXT("✓") : TEXT("✗"), *Condition.Label, *Condition.ReadValue)))
				.Font(Font(true, Small))
				.ColorAndOpacity(Condition.bPassed ? Color(&UWB_AIDebugStyleProfile::ConditionTrue) : Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle))
			];
		}
	}

	// The unfolded active branch: rebuilt only when its path or its final decision changes.
	const int32 Active = ActiveRootIndex();
	FString Key = FString::FromInt(Active);
	for (const FWB_AIBranchState& Deep : CachedSnapshot.ActivePath)
	{
		Key += FString::Printf(TEXT("|%d%d%s%s"), Deep.Depth, static_cast<int32>(Deep.Status), *Deep.Label, *Deep.Reason);
	}
	Key += CachedSnapshot.ActiveTask;
	if (Key != ExpandKey && ExpandBoxes.Num() > 0)
	{
		ExpandKey = Key;
		bChanged = true;
		for (const TSharedPtr<SVerticalBox>& Box : ExpandBoxes)
		{
			Box->ClearChildren();
		}
		if (ExpandBoxes.IsValidIndex(Active))
		{
			const TSharedPtr<SVerticalBox>& Sub = ExpandBoxes[Active];
			auto AddSubRow = [&](int32 Depth, EWB_AIBranchStatus Status, const FString& Label, const FString& Reason)
			{
				Sub->AddSlot().AutoHeight().Padding(Depth * Value(&UWB_AIDebugStyleProfile::IndentPerLevel), Step * 0.75f, 0.f, Step * 0.75f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.5f, 0.f)
					[
						MakeStateShape(Status, Value(&UWB_AIDebugStyleProfile::StateShapeSize))
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).AutoWrapText(true)
						.Text(Txt(Reason.IsEmpty() ? Label : FString::Printf(TEXT("%s  -  %s"), *Label, *Reason)))
						.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold")))
						.ColorAndOpacity(Status == EWB_AIBranchStatus::Active ? FLinearColor::White : Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle))
					]
				];
			};
			for (const FWB_AIBranchState& Deep : CachedSnapshot.ActivePath)
			{
				AddSubRow(FMath::Max(0, Deep.Depth - 1), Deep.Status, Deep.Label, Deep.Reason);
			}
			AddSubRow(CachedSnapshot.ActivePath.Num(), EWB_AIBranchStatus::Active, CachedSnapshot.ActiveTask, FString());
		}
	}
	return bChanged;
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeLog()
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = SelectedBot.Get();

	TSharedRef<SHorizontalBox> Header = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("Log", "Decision log")).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold")))
			.ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(Txt(Debug && Bot ? FString::Printf(TEXT("| %s | filter:"), *Debug->GetBotDisplayName(Bot)) : FString()))
			.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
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
				SNew(STextBlock).Text(Txt(KindLabel(Kind))).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
			]
		];
	}
	Header->AddSlot().FillWidth(1.f);
	Header->AddSlot().AutoWidth()
	[
		MakeButton(TEXT("Copy as Markdown"), Debug && Bot, FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnCopyLog))
	];

	// The entries in their own scroll list of fixed height (LogHeight): the page does not grow, the scroll stays at each new entry.
	LogItems.Reset();
	LogKey.Reset();
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[Header];
	Box->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]];
	Box->AddSlot().AutoHeight()
	[
		SNew(SBox).HeightOverride(Value(&UWB_AIDebugStyleProfile::LogHeight))
		[
			SAssignNew(LogList, SListView<TSharedPtr<FWB_AILogEntry>>)
			.ListItemsSource(&LogItems)
			.SelectionMode(ESelectionMode::None)
			.OnGenerateRow(this, &SWB_AIInspectorPanel::MakeLogRow)
		]
	];
	return MakeCardFrame(Box);
}

TSharedRef<ITableRow> SWB_AIInspectorPanel::MakeLogRow(TSharedPtr<FWB_AILogEntry> Entry, const TSharedRef<STableViewBase>& OwnerTable)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	return SNew(STableRow<TSharedPtr<FWB_AILogEntry>>, OwnerTable)
		.Style(&FAppStyle::Get().GetWidgetStyle<FTableRowStyle>("TableView.NoHoverTableRow"))
		.Padding(FMargin(Step * 3.f, Step * 1.5f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 3.f, 0.f)
			[
				SNew(SBox).WidthOverride(Step * 14.f)[SNew(STextBlock).Text(Txt(FormatClock(Entry->Time))).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextDim))]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 3.f, 0.f)
			[
				SNew(SBox).WidthOverride(Step * 14.f)[SNew(STextBlock).Text(Txt(KindLabel(Entry->Kind))).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::Link))]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock).Text(Txt(Entry->Text)).AutoWrapText(true).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle))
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

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeCardBlock(const FCardBlock& Block)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 2.f)
	[
		SNew(STextBlock).Text(Txt(Block.Title)).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
	];
	Box->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]];
	for (const TPair<FString, FString>& Row : Block.Rows)
	{
		// The value is read from the cache at each frame: the card is rebuilt only when its rows change.
		const FString ValueKey = Block.Title + TEXT("|") + Row.Key;
		Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 1.5f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(Txt(Row.Key)).Font(Font(true, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).MaxDesiredWidth(Value(&UWB_AIDebugStyleProfile::CardColumnWidth) * 0.6f)
				[
					SNew(STextBlock).AutoWrapText(true).Justification(ETextJustify::Right)
					.Text_Lambda([this, ValueKey]() { return Txt(CardValues.FindRef(ValueKey)); })
					.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("Medium"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
				]
			]
		];
	}
	return MakeCardFrame(Box);
}

// ---- Build ----

void SWB_AIInspectorPanel::BuildToolbar()
{
	ToolbarBox->ClearChildren();
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	const UWB_AIDebugStyleProfile* Configured = GetDefault<UWB_ToolsDeveloperSettings>()->AIDebugStyle.Get();
	const bool bInPIE = GEditor && GEditor->PlayWorld != nullptr;

	TSharedRef<SWrapBox> Bar = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(ToolbarBox, Value(&UWB_AIDebugStyleProfile::SpacingStep) * 10.f); }).InnerSlotPadding(FVector2D(Step * 3.f, Step * 2.f));
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(STextBlock).Text(LOCTEXT("Title", "WB Tools > Debug > AI Inspector"))
		.Font(Font(false, Value(&UWB_AIDebugStyleProfile::TitleSize), TEXT("Bold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
	];
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(SBox)
		.MinDesiredHeight(Value(&UWB_AIDebugStyleProfile::MinClickHeight))
		.ToolTipText(bInPIE ? LOCTEXT("StopTip", "Stops the running Play In Editor.") : LOCTEXT("PlayTip", "Play In Editor, the same command as the Play button of the editor toolbar."))
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ContentPadding(FMargin(Step * 1.5f, Step))
			.IsEnabled(GEditor != nullptr)
			.OnClicked(FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnPlayStop))
			[
				// The editor icons and accent colors (green triangle, red square), as on the editor toolbar.
				SNew(SImage)
				.Image(FAppStyle::GetBrush(bInPIE ? "PlayWorld.StopPlaySession.Small" : "PlayWorld.PlayInViewport"))
				.ColorAndOpacity(bInPIE ? FStyleColors::AccentRed : FStyleColors::AccentGreen)
			]
		]
	];
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_AIDebugStyleProfile::ControlRadius), Color(&UWB_AIDebugStyleProfile::Border), 1.f))
		.Padding(Step * 2.f, Step)
		[
			// The clock moves at each frame without rebuilding the toolbar.
			SNew(STextBlock)
			.Text_Lambda([]()
			{
				const UWB_AIDebugSubsystem* PIEDebug = UWB_AIInspectorLibrary::GetPIEDebug();
				return Txt(PIEDebug ? FString::Printf(TEXT("%s | seed %d"), *UWB_AIInspectorLibrary::GetSessionText(), PIEDebug->GetSeed()) : FString(TEXT("No PIE")));
			})
			.Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		]
	];

	// Game speed: a section of its own (the whole match, not only the AI). Read and written at each frame, the toolbar is not rebuilt for it.
	{
		float SpeedMin = 1.f;
		float SpeedMax = 1.f;
		float SpeedStep = 0.f;
		UWB_GameSpeedLibrary::GetGameSpeedRange(SpeedMin, SpeedMax, SpeedStep);
		const float DefaultSpeed = GetDefault<UWB_ToolsUserSettings>()->DefaultGameSpeed;
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_AIDebugStyleProfile::ControlRadius), Color(&UWB_AIDebugStyleProfile::Border), 1.f))
			.Padding(Step * 2.f, Step * 0.5f)
			.ToolTipText(LOCTEXT("GameSpeedTip", "Game speed of the match (1 = normal, 0.5 = half speed). Same as the console command WB.Debug.GameSpeed. Each Play starts at Editor Preferences > WB Tools > Default Game Speed; limits in Project Settings > Game > WB Debug."))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
				[
					SNew(STextBlock).Text(LOCTEXT("GameSpeed", "Game speed")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(Step * 35.f)
					[
						SNew(SSlider)
						.MinValue(SpeedMin)
						.MaxValue(SpeedMax)
						.StepSize(SpeedStep)
						.MouseUsesStep(true)
						.IsEnabled(bInPIE)
						.Value_Lambda([]()
						{
							UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
							return World ? UWB_GameSpeedLibrary::GetGameSpeed(World) : 1.f;
						})
						.OnValueChanged_Lambda([](float NewSpeed)
						{
							if (UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld())
							{
								UWB_GameSpeedLibrary::SetGameSpeed(World, NewSpeed);
							}
						})
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Step * 2.f, 0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([]()
					{
						UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
						return Txt(FString::Printf(TEXT("x%.2f"), World ? UWB_GameSpeedLibrary::GetGameSpeed(World) : 1.f));
					})
					.Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeButton(TEXT("Reset"), bInPIE, FOnClicked::CreateLambda([DefaultSpeed]()
					{
						if (UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld())
						{
							UWB_GameSpeedLibrary::SetGameSpeed(World, DefaultSpeed);
						}
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(), FString::Printf(TEXT("Back to your default speed: x%.2f (Editor Preferences > WB Tools)."), DefaultSpeed))
				]
			]
		];
	}

	if (!Configured)
	{
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("NoStyle", "AI Debug Style not set (Project Settings > WB Tools): default charter"))
			.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::Cut))
		];
	}

	TArray<FString> Active;
	if (Debug)
	{
		AController* Bot = SelectedBot.Get();
		const TArray<AController*> AllBots = Debug->GetDebugBots(-1);
		bool bAllPaused = AllBots.Num() > 0;
		bool bAnyPaused = false;
		for (AController* Each : AllBots)
		{
			bAllPaused &= Debug->IsBotPaused(Each);
			bAnyPaused |= Debug->IsBotPaused(Each);
		}
		const bool bBotPaused = Bot && Debug->IsBotPaused(Bot);
		TWeakObjectPtr<AController> WeakBot = Bot;

		// Pause and step: every bot (goalkeepers included), or the selected one.
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(bAllPaused ? TEXT("Resume AI") : TEXT("Pause AI"), AllBots.Num() > 0,
				Act([bAllPaused](UWB_AIDebugSubsystem& D) { D.SetAllBotsPaused(!bAllPaused); }), bAllPaused)]
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(bBotPaused ? TEXT("Resume bot") : TEXT("Pause bot"), Bot != nullptr,
				Act([WeakBot, bBotPaused](UWB_AIDebugSubsystem& D) { D.SetBotPaused(WeakBot.Get(), !bBotPaused); }), bBotPaused)]
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(TEXT("Step"), bBotPaused, Act([WeakBot](UWB_AIDebugSubsystem& D) { D.StepBot(WeakBot.Get()); }))]
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(TEXT("Step all"), bAnyPaused, Act([](UWB_AIDebugSubsystem& D)
				{
					for (AController* Each : D.GetDebugBots(-1))
					{
						D.StepBot(Each);
					}
				}))]
		];

		// Counter of the active debug settings: a click lists them, with Reset all to Auto.
		Active = Debug->GetActiveDebugSettings();
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			MakeButton(FString::Printf(TEXT("%d override%s"), Active.Num(), Active.Num() == 1 ? TEXT("") : TEXT("s")), true,
				FOnClicked::CreateLambda([this]() { bShowOverrides = !bShowOverrides; bDirty = true; return FReply::Handled(); }), bShowOverrides,
				Active.Num() > 0 ? TOptional<FLinearColor>(Color(&UWB_AIDebugStyleProfile::Cut)) : TOptional<FLinearColor>())
		];

		// Cameras: a player camera only for a human who plays.
		TSharedRef<SHorizontalBox> Cameras = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("Camera", "Camera")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
			];
		TArray<TPair<EWB_AIDebugCamera, FString>> CameraList = { { EWB_AIDebugCamera::Ball, TEXT("Ball") } };
		const EWB_AIDebugCamera PlayerCameras[] = { EWB_AIDebugCamera::Player1, EWB_AIDebugCamera::Player2, EWB_AIDebugCamera::Player3, EWB_AIDebugCamera::Player4 };
		for (int32 Player = 1; Player <= 4; ++Player)
		{
			if (Debug->GetHumanPlayerPawn(Player))
			{
				CameraList.Add({ PlayerCameras[Player - 1], FString::Printf(TEXT("P%d"), Player) });
			}
		}
		CameraList.Add({ EWB_AIDebugCamera::SelectedBot, TEXT("Selected bot") });
		CameraList.Add({ EWB_AIDebugCamera::GodView, TEXT("God View") });
		for (const TPair<EWB_AIDebugCamera, FString>& Entry : CameraList)
		{
			const EWB_AIDebugCamera Camera = Entry.Key;
			Cameras->AddSlot().AutoWidth()[MakeButton(Entry.Value, true, Act([Camera](UWB_AIDebugSubsystem& D) { D.SetDebugCamera(Camera); }), Debug->GetDebugCamera() == Camera)];
		}
		if (Debug->GetDebugCamera() == EWB_AIDebugCamera::GodView)
		{
			const bool bOrtho = Debug->IsGodViewOrthographic();
			Cameras->AddSlot().AutoWidth().Padding(Step * 2.f, 0.f, 0.f, 0.f)[MakeButton(bOrtho ? TEXT("Orthographic") : TEXT("Perspective"), true,
				Act([bOrtho](UWB_AIDebugSubsystem& D) { D.SetGodViewOrthographic(!bOrtho); }))];
			Cameras->AddSlot().AutoWidth()[MakeButton(TEXT("Reset framing"), true, Act([](UWB_AIDebugSubsystem& D) { D.ResetGodViewFraming(); }))];
		}
		Bar->AddSlot().VAlign(VAlign_Center)[Cameras];

		// World labels.
		TSharedRef<SHorizontalBox> Labels = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("Labels", "Labels")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
			];
		const TArray<TPair<EWB_AILabelMode, FString>> LabelList = {
			{ EWB_AILabelMode::Off, TEXT("Off") }, { EWB_AILabelMode::Focus, TEXT("Focus") }, { EWB_AILabelMode::All, TEXT("All") } };
		for (const TPair<EWB_AILabelMode, FString>& Entry : LabelList)
		{
			const EWB_AILabelMode Mode = Entry.Key;
			Labels->AddSlot().AutoWidth()[MakeButton(Entry.Value, true, Act([Mode](UWB_AIDebugSubsystem& D) { D.SetLabelMode(Mode); }), Debug->GetLabelMode() == Mode)];
		}
		Bar->AddSlot().VAlign(VAlign_Center)[Labels];

		// 3D layers menu.
		int32 LayersOn = 0;
		for (int32 Index = 0; Index <= static_cast<int32>(WB_LastAIDebugLayer); ++Index)
		{
			LayersOn += Debug->IsLayerOn(static_cast<EWB_AIDebugLayer>(Index)) ? 1 : 0;
		}
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			MakeButton(FString::Printf(TEXT("3D layers (%d)"), LayersOn), true,
				FOnClicked::CreateLambda([this]() { bShowLayers = !bShowLayers; bDirty = true; return FReply::Handled(); }), bShowLayers)
		];
	}

	// Texts above the characters: a personal setting, available outside PIE too (applied at the next Play).
	const FGameplayTagContainer& HiddenChannels = GetDefault<UWB_ToolsUserSettings>()->HiddenOverheadChannels;
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		MakeButton(HiddenChannels.IsEmpty() ? FString(TEXT("Overhead")) : FString::Printf(TEXT("Overhead (%d hidden)"), HiddenChannels.Num()), true,
			FOnClicked::CreateLambda([this]() { bShowOverhead = !bShowOverhead; bDirty = true; return FReply::Handled(); }), bShowOverhead,
			TOptional<FLinearColor>(), TEXT("Debug texts above the characters, by channel: hide the ones you do not need (kept in Editor Preferences)."))
	];

	TSharedRef<SHorizontalBox> Pages = SNew(SHorizontalBox);
	const TArray<TPair<EWB_AIInspectorPage, FString>> PageList = {
		{ EWB_AIInspectorPage::Ladder, TEXT("Ladder") }, { EWB_AIInspectorPage::Switches, TEXT("Switches") }, { EWB_AIInspectorPage::Tests, TEXT("Tests") } };
	for (const TPair<EWB_AIInspectorPage, FString>& Entry : PageList)
	{
		Pages->AddSlot().AutoWidth()[MakeButton(Entry.Value, true, FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnSelectPage, Entry.Key), Page == Entry.Key)];
	}
	Bar->AddSlot().VAlign(VAlign_Center)[Pages];

	TSharedRef<SVerticalBox> Content = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Bar];

	// Overrides list: one line each, and Reset all to Auto.
	if (Debug && bShowOverrides)
	{
		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		if (Active.IsEmpty())
		{
			List->AddSlot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("NoOverride", "Every switch on Auto, no Solo, no Mute, no pause.")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))];
		}
		for (const FString& Line : Active)
		{
			List->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)[SNew(STextBlock).Text(Txt(Line)).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::Cut))];
		}
		Content->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[List]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[MakeButton(TEXT("Reset all to Auto"), Active.Num() > 0, Act([](UWB_AIDebugSubsystem& D) { D.ResetAllDebugSettings(); }))]
		];
	}

	// 3D layers: each one alone, for the selected bot or every bot.
	if (Debug && bShowLayers)
	{
		TSharedRef<SWrapBox> Layers = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(ToolbarBox, Value(&UWB_AIDebugStyleProfile::SpacingStep) * 10.f); }).InnerSlotPadding(FVector2D(Step * 3.f, Step));
		const bool bAll = Debug->AreLayersForAllBots();
		Layers->AddSlot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(TEXT("Selected bot"), true, Act([](UWB_AIDebugSubsystem& D) { D.SetLayersForAllBots(false); }), !bAll)]
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(TEXT("All bots"), true, Act([](UWB_AIDebugSubsystem& D) { D.SetLayersForAllBots(true); }), bAll)]
		];
		for (int32 Index = 0; Index <= static_cast<int32>(WB_LastAIDebugLayer); ++Index)
		{
			const EWB_AIDebugLayer Layer = static_cast<EWB_AIDebugLayer>(Index);
			Layers->AddSlot().VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked(Debug->IsLayerOn(Layer) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
				.ToolTipText(Txt(LayerTooltip(Layer)))
				.OnCheckStateChanged_Lambda([this, Layer](ECheckBoxState State)
				{
					if (UWB_AIDebugSubsystem* PIEDebug = UWB_AIInspectorLibrary::GetPIEDebug())
					{
						PIEDebug->SetLayer(Layer, State == ECheckBoxState::Checked);
					}
					bDirty = true;
				})
				[
					SNew(STextBlock).Text(UEnum::GetDisplayValueAsText(Layer)).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
				]
			];
		}
		Content->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)[Layers];
	}

	// Overhead channels: shown / hidden, and whether something draws on the channel now.
	if (bShowOverhead)
	{
		TSharedRef<SWrapBox> Channels = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(ToolbarBox, Value(&UWB_AIDebugStyleProfile::SpacingStep) * 10.f); }).InnerSlotPadding(FVector2D(Step * 3.f, Step));
		const UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
		Channels->AddSlot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(TEXT("Show all"), !HiddenChannels.IsEmpty(), FOnClicked::CreateLambda([this]()
				{
					UWB_AIInspectorLibrary::SetOverheadChannel(TEXT("all"), false);
					bDirty = true;
					return FReply::Handled();
				}))]
			+ SHorizontalBox::Slot().AutoWidth()[MakeButton(TEXT("Hide all"), true, FOnClicked::CreateLambda([this]()
				{
					UWB_AIInspectorLibrary::SetOverheadChannel(TEXT("all"), true);
					bDirty = true;
					return FReply::Handled();
				}))]
		];
		for (const FGameplayTag& Channel : UWB_DebugTextSubsystem::GetOverheadChannels())
		{
			const FString Name = Channel.ToString().RightChop(FCString::Strlen(TEXT("Debug.Overhead.")));
			const bool bDrawn = World && UWB_DebugTextSubsystem::IsOverheadChannelActive(World, Channel);
			Channels->AddSlot().VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked(HiddenChannels.HasTagExact(Channel) ? ECheckBoxState::Unchecked : ECheckBoxState::Checked)
				.ToolTipText(Txt(OverheadTooltip(Name)))
				.OnCheckStateChanged_Lambda([this, Name](ECheckBoxState State)
				{
					UWB_AIInspectorLibrary::SetOverheadChannel(Name, State != ECheckBoxState::Checked);
					bDirty = true;
				})
				[
					SNew(STextBlock).Text(Txt(bDrawn || !World ? Name : FString::Printf(TEXT("%s (nothing drawn)"), *Name))).Font(Font(false, Small))
					.ColorAndOpacity(bDrawn || !World ? Color(&UWB_AIDebugStyleProfile::TextPrimary) : Color(&UWB_AIDebugStyleProfile::TextDim))
				]
			];
		}
		Content->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)[Channels];
	}

	ToolbarBox->AddSlot().AutoHeight()
	[
		SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Surface), 0.f))
		.Padding(Step * 5.f, Step * 3.f)
		[
			Content
		]
	];
	ToolbarBox->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]];
}

void SWB_AIInspectorPanel::BuildBotList()
{
	LeftBox->ClearChildren();
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	if (!Debug)
	{
		return;
	}
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	LeftBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeSectionTitle(TEXT("Bots (mixing table)"))];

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
			TSharedRef<STextBlock> Summary = SNew(STextBlock).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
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
				.BorderImage(Rounded(bSelected ? Color(&UWB_AIDebugStyleProfile::ActiveBackground) : FLinearColor::Transparent, 0.f))
				.Padding(0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride(Value(&UWB_AIDebugStyleProfile::ActiveStripeWidth))
						[
							SNew(SBorder).BorderImage(Rounded(bSelected ? Color(&UWB_AIDebugStyleProfile::Active) : FLinearColor::Transparent, 0.f))
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(Step * 2.f, Step * 2.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(Txt(Name)).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
						]
						+ SVerticalBox::Slot().AutoHeight()[Summary]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step, 0.f)
					[
						MakeButton(TEXT("S"), Bot.IsValid(), OnSolo, bSolo, TOptional<FLinearColor>(),
							bSolo ? TEXT("Solo on this bot: click to end Solo (every bot plays again).") : TEXT("Solo: only this bot plays, every other bot is muted (paused, no decision)."))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
					[
						MakeButton(TEXT("M"), Bot.IsValid(), OnMute, bMuted, TOptional<FLinearColor>(),
							bMuted ? TEXT("Muted: click to let this bot play again.") : TEXT("Mute: this bot is paused and takes no decision; the others play."))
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
							return Rounded(FLinearColor::Transparent, 0.f, bHovered ? Color(&UWB_AIDebugStyleProfile::Active) : FLinearColor::Transparent, bHovered ? 1.f : 0.f);
						})
						[
							Content
						]
					];
				*RowHolder = RowButton;
			}
			Rows->AddSlot().AutoHeight()[Content];
			Rows->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::RowSeparator), 0.f))]];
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
					SNew(SBox).WidthOverride(Step * 2.5f).HeightOverride(Step * 2.5f)[SNew(SBorder).BorderImage(Rounded(TeamColor(Team), Value(&UWB_AIDebugStyleProfile::RingWidth)))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(STextBlock).Text(Txt(TeamName(Team))).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
				]
			]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]]
			+ SVerticalBox::Slot().AutoHeight()[Rows];
		LeftBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeCardFrame(TeamCard)];
	}
	LeftBox->AddSlot().AutoHeight()
	[
		SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("MixingNote", "S: Solo (every other bot muted). M: Mute (the bot is paused). Goalkeeper bots are in the list; a human is read only."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];
}

void SWB_AIInspectorPanel::BuildCenter()
{
	CenterBox->ClearChildren();
	// The live parts belong to the ladder page: forgotten until it is built again.
	ConditionBoxes.Reset();
	ConditionKeys.Reset();
	ExpandBoxes.Reset();
	ExpandKey.Reset();
	LogList.Reset();
	LogKey.Reset();
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	if (!Debug)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, Step * 10.f)
		[
			SNew(STextBlock).Text(LOCTEXT("NoPIE", "Start PIE to inspect bots (Play button above).")).Justification(ETextJustify::Center)
			.Font(Font(false, Value(&UWB_AIDebugStyleProfile::TitleSize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
		return;
	}
	if (Page == EWB_AIInspectorPage::Switches)
	{
		BuildSwitchesPage(Debug);
		return;
	}
	if (Page == EWB_AIInspectorPage::Tests)
	{
		BuildTestsPage(Debug);
		return;
	}
	BuildLadderPage(Debug);
}

void SWB_AIInspectorPanel::BuildLadderPage(UWB_AIDebugSubsystem* Debug)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	AController* Bot = SelectedBot.Get();
	if (!Bot)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, Step * 10.f)
		[
			SNew(STextBlock).AutoWrapText(true).Justification(ETextJustify::Center)
			.Text(LOCTEXT("NoBot", "No bot: BT_FieldPlayer runs on the field places of the 4v4 (bUseFieldPlayerBehaviorTree on the bot controller); a goalkeeper bot shows once it plays."))
			.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
		return;
	}

	// Header: bot name, root, legend of the shapes.
	TSharedRef<SWrapBox> Legend = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(CenterBox, Value(&UWB_AIDebugStyleProfile::BotListWidth)); }).InnerSlotPadding(FVector2D(Step * 3.f, Step));
	const TArray<TPair<EWB_AIBranchStatus, FString>> LegendItems = {
		{ EWB_AIBranchStatus::Active, TEXT("active") }, { EWB_AIBranchStatus::ConditionFalse, TEXT("condition false") },
		{ EWB_AIBranchStatus::Cut, TEXT("cut (debug)") }, { EWB_AIBranchStatus::NotEvaluated, TEXT("not evaluated") } };
	for (const TPair<EWB_AIBranchStatus, FString>& Item : LegendItems)
	{
		Legend->AddSlot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 1.5f, 0.f)[MakeStateShape(Item.Key, Step * 2.5f)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(Txt(Item.Value)).Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))]
		];
	}
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.f, 0.f, Step * 3.f, 0.f)
		[
			SNew(STextBlock).Text(Txt(Debug->GetBotDisplayName(Bot))).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BotNameSize), TEXT("Bold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.f, 0.f, Step * 3.f, Step * 0.5f)
		[
			SNew(STextBlock)
			.Text(bCachedGoalkeeper ? LOCTEXT("RootGoalkeeper", "Priority ladder | goalkeeper brain (AI.Keeper.*)") : LOCTEXT("Root", "Priority ladder | root BT_FieldPlayer"))
			.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[Legend]
	];

	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeScopeSelector()];

	TSharedRef<SVerticalBox> Ladder = SNew(SVerticalBox);
	for (int32 Index = 0; Index < CachedSnapshot.RootBranches.Num(); ++Index)
	{
		Ladder->AddSlot().AutoHeight()[MakeLadderRow(Index)];
	}
	if (CachedSnapshot.RootBranches.IsEmpty())
	{
		Ladder->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 3.f)
		[
			SNew(STextBlock).Text(LOCTEXT("NoLadder", "No decision yet: the bot has not evaluated its brain.")).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize)))
			.ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
	}
	// No active branch: the room of the unfolded branch stays, so the ladder keeps its size.
	Ladder->AddSlot().AutoHeight()
	[
		SNew(SBox)
		.HeightOverride(Value(&UWB_AIDebugStyleProfile::LadderExpandHeight))
		.Visibility_Lambda([this]() { return ActiveRootIndex() == INDEX_NONE ? EVisibility::Visible : EVisibility::Collapsed; })
	];
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeCardFrame(Ladder)];
	CenterBox->AddSlot().AutoHeight()[MakeLog()];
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
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeSectionTitle(bCachedGoalkeeper ? TEXT("Goalkeeper card") : TEXT("Bot card"))];
	for (const FCardBlock& Block : CardBlocks)
	{
		RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeCardBlock(Block)];
	}
}

void SWB_AIInspectorPanel::BuildSwitchesPage(UWB_AIDebugSubsystem* Debug)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	AController* Bot = SelectedBot.Get();
	UGameplayTagsManager& Tags = UGameplayTagsManager::Get();

	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 3.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("SwitchesTitle", "Switches and coordinator locks")).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BotNameSize), TEXT("Bold")))
			.ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(Txt(Bot ? FString::Printf(TEXT("positions read for %s"), *Debug->GetBotDisplayName(Bot)) : FString(TEXT("no bot selected"))))
			.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		]
	];
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeScopeSelector()];
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
	[
		SNew(STextBlock).AutoWrapText(true)
		.Text(LOCTEXT("SwitchesHelp", "Off on a parent cuts its children. Forced: type the value first (measure: value; draw: option number from 0; Band 1-3, Task 1-4, Tokens: count; Target: enemy number; goalkeeper Threat and AtPost: 1 yes / 0 no), then click Forced. AI.Keeper.*: the goalkeeper brain (a Forced branch runs first whenever it can)."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];

	const TArray<FString> Roots = { TEXT("AI.Branch"), TEXT("AI.Measure"), TEXT("AI.Draw"), TEXT("AI.Coord"), TEXT("AI.Keeper") };
	for (const FString& RootName : Roots)
	{
		const FGameplayTag RootTag = FGameplayTag::RequestGameplayTag(FName(*RootName), false);
		if (!RootTag.IsValid())
		{
			continue;
		}
		TArray<FGameplayTag> List = { RootTag };
		TArray<FGameplayTag> Children;
		Tags.RequestGameplayTagChildren(RootTag).GetGameplayTagArray(Children);
		Children.Sort([](const FGameplayTag& A, const FGameplayTag& B) { return A.ToString() < B.ToString(); });
		List.Append(Children);
		const bool bBranches = RootName == TEXT("AI.Branch");
		TArray<FString> RootParts;
		const int32 RootDepth = RootName.ParseIntoArray(RootParts, TEXT("."));

		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		for (const FGameplayTag& GateTag : List)
		{
			TArray<FString> Parts;
			const int32 Depth = GateTag.ToString().ParseIntoArray(Parts, TEXT(".")) - RootDepth;
			FString Comment;
			if (const TSharedPtr<FGameplayTagNode> Node = Tags.FindTagNode(GateTag))
			{
				Comment = Node->GetDevComment();
			}
			float ForcedValue = 0.f;
			int32 ForcedResult = 0;
			const EWB_AIGateMode Mode = Debug->GetGateMode(GateTag, Bot, ForcedValue, ForcedResult);
			// Goalkeeper: only its measures take a value, its branches are switches.
			const bool bHasValue = RootName == TEXT("AI.Keeper") ? GateTag.ToString().StartsWith(TEXT("AI.Keeper.Measure."))
				: (!bBranches && GateTag != RootTag && !GateTag.ToString().EndsWith(TEXT("WallMemory")));

			// Hint of the forced value: the enemies of Target, the options of the last draw of the selected bot.
			FString Hint;
			if (GateTag.ToString() == TEXT("AI.Coord.Target") && Bot)
			{
				const TArray<APawn*> Options = Debug->GetTargetOptions(Bot);
				for (int32 Index = 0; Index < Options.Num(); ++Index)
				{
					Hint += FString::Printf(TEXT("%s%d %s"), Index > 0 ? TEXT(" / ") : TEXT(""), Index + 1, *GetNameSafe(Options[Index]));
				}
			}
			FWB_AIDrawRecord Draw;
			if (Bot && GateTag.ToString().StartsWith(TEXT("AI.Draw.")) && Debug->GetBotDraw(Bot, GateTag, Draw))
			{
				for (int32 Index = 0; Index < Draw.Options.Num(); ++Index)
				{
					Hint += FString::Printf(TEXT("%s%d %s"), Index > 0 ? TEXT(" / ") : TEXT(""), Index, *Draw.Options[Index]);
				}
			}

			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(Depth * Value(&UWB_AIDebugStyleProfile::IndentPerLevel), 0.f, Step * 2.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Txt(Parts.Num() > 0 ? Parts.Last() : GateTag.ToString())).ToolTipText(Txt(FString::Printf(TEXT("%s\n%s"), *GateTag.ToString(), *Comment)))
						.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), GateTag == RootTag ? TEXT("Bold") : TEXT("SemiBold")))
						.ColorAndOpacity(Mode == EWB_AIGateMode::Off ? Color(&UWB_AIDebugStyleProfile::Cut)
							: (Mode == EWB_AIGateMode::Forced ? Color(&UWB_AIDebugStyleProfile::Active) : Color(&UWB_AIDebugStyleProfile::TextPrimary)))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).AutoWrapText(true).Text(Txt(Hint.IsEmpty() ? Comment : FString::Printf(TEXT("%s  [%s]"), *Comment, *Hint)))
						.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
					]
				];
			if (bHasValue)
			{
				const FGameplayTag ValueTag = GateTag;
				Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
				[
					SNew(SBox).WidthOverride(Step * 18.f)
					[
						SNew(SNumericEntryBox<float>)
						.Value_Lambda([this, ValueTag]() { return TOptional<float>(ForcedValues.FindRef(ValueTag)); })
						.OnValueCommitted_Lambda([this, ValueTag](float NewValue, ETextCommit::Type)
						{
							ForcedValues.Add(ValueTag, NewValue);
							// Already Forced: the new value applies at once.
							UWB_AIDebugSubsystem* PIEDebug = UWB_AIInspectorLibrary::GetPIEDebug();
							float Unused = 0.f;
							int32 UnusedResult = 0;
							if (PIEDebug && PIEDebug->GetGateMode(ValueTag, SelectedBot.Get(), Unused, UnusedResult) == EWB_AIGateMode::Forced)
							{
								ApplyGate(ValueTag, EWB_AIGateMode::Forced);
							}
						})
					]
				];
			}
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[MakeSwitch(Mode, GateTag)];
			Rows->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 1.5f)[Row];
			Rows->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::RowSeparator), 0.f))]];
		}
		CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeCardFrame(Rows)];
	}
}

void SWB_AIInspectorPanel::BuildTestsPage(UWB_AIDebugSubsystem* Debug)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	AController* Bot = SelectedBot.Get();
	TWeakObjectPtr<AController> WeakBot = Bot;

	auto CardWithHeader = [&](TSharedRef<SWidget> HeaderWidget, TSharedRef<SWidget> Body)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
		[
			MakeCardFrame(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[HeaderWidget]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]]
				+ SVerticalBox::Slot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[Body])
		];
	};
	auto Card = [&](const FString& Title, TSharedRef<SWidget> Body)
	{
		CardWithHeader(SNew(STextBlock).Text(Txt(Title)).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary)), Body);
	};

	if (!LastMessage.IsEmpty())
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
		[
			SNew(STextBlock).AutoWrapText(true).Text(Txt(LastMessage)).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::Link))
		];
	}

	// Provoked situations: the same path as the real event.
	TSharedRef<SWrapBox> Events = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(CenterBox, Value(&UWB_AIDebugStyleProfile::SpacingStep) * 6.f); }).InnerSlotPadding(FVector2D(Step * 2.f, Step * 2.f));
	const TArray<EWB_AIDebugEvent> BotEvents = { EWB_AIDebugEvent::GiveBall, EWB_AIDebugEvent::PassToBot, EWB_AIDebugEvent::Stun, EWB_AIDebugEvent::EnergyEmpty,
		EWB_AIDebugEvent::EnergyFull, EWB_AIDebugEvent::WallUnbreakable, EWB_AIDebugEvent::Go };
	for (const EWB_AIDebugEvent Event : BotEvents)
	{
		const bool bNeedsBot = Event != EWB_AIDebugEvent::Go;
		Events->AddSlot()
		[
			MakeButton(UEnum::GetDisplayValueAsText(Event).ToString(), !bNeedsBot || Bot != nullptr, FOnClicked::CreateLambda([this, Event, WeakBot]()
			{
				if (UWB_AIDebugSubsystem* PIEDebug = UWB_AIInspectorLibrary::GetPIEDebug())
				{
					PIEDebug->TriggerEvent(Event, WeakBot.Get(), FVector::ZeroVector, LastMessage);
				}
				bDirty = true;
				return FReply::Handled();
			}))
		];
	}
	const bool bArmed = Debug->IsFreeBallClickArmed();
	Events->AddSlot()
	[
		MakeButton(bArmed ? TEXT("Free ball: click in the God View...") : TEXT("Free ball at a point"), true, Act([](UWB_AIDebugSubsystem& D)
		{
			if (D.GetDebugCamera() != EWB_AIDebugCamera::GodView)
			{
				D.SetDebugCamera(EWB_AIDebugCamera::GodView);
			}
			D.ArmFreeBallClick();
		}), bArmed)
	];
	// Header: the selected bot and the holder of the ball (the same player twice when the selected bot holds it), each with its team swatch.
	const float Body = Value(&UWB_AIDebugStyleProfile::BodySize);
	auto Swatch = [this, Step](TAttribute<FLinearColor> TeamFill, TAttribute<EVisibility> Shown)
	{
		return SNew(SBox).WidthOverride(Step * 2.5f).HeightOverride(Step * 2.5f).Visibility(Shown)
			[
				SNew(SBorder).BorderImage_Lambda([this, TeamFill]() { return Rounded(TeamFill.Get(), Value(&UWB_AIDebugStyleProfile::RingWidth)); })
			];
	};
	auto HeaderRow = [&](const FString& Title, TSharedRef<SWidget> SwatchWidget, TAttribute<FText> Name)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(Txt(Title)).Font(Font(false, Body, TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)[SwatchWidget]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Name).Font(Font(false, Body, TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
			];
	};
	const int32 BotTeam = Bot ? UWB_TeamLibrary::GetTeamOf(Bot->GetPawn()) : -1;
	const FString BotName = Bot ? Debug->GetBotDisplayName(Bot) : FString(TEXT("no bot selected"));
	// The holder changes during play: read at each frame, the page is not rebuilt for it.
	auto FindHolder = []() -> APawn*
	{
		UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
		TArray<AActor*> Balls;
		if (World)
		{
			UWB_BallPossessionSubsystem::GetRegisteredBalls(World, Balls);
		}
		return Balls.Num() > 0 ? Cast<APawn>(UWB_BallPossessionSubsystem::GetBallPossessor(World, Balls[0])) : nullptr;
	};
	// Ball holder: a card of its own, above the selected bot.
	CardWithHeader(
		SNew(STextBlock).Text(LOCTEXT("BallHolder", "Ball holder")).Font(Font(false, Body, TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary)),
			HeaderRow(TEXT(""),
				Swatch(TAttribute<FLinearColor>::CreateLambda([FindHolder]() { const APawn* Holder = FindHolder(); return Holder ? TeamColor(UWB_TeamLibrary::GetTeamOf(Holder)) : FLinearColor::Transparent; }),
					TAttribute<EVisibility>::CreateLambda([FindHolder]() { return FindHolder() ? EVisibility::Visible : EVisibility::Collapsed; })),
				TAttribute<FText>::CreateLambda([FindHolder]()
				{
					const APawn* Holder = FindHolder();
					if (!Holder)
					{
						return Txt(TEXT("free ball"));
					}
					const UWB_AIDebugSubsystem* PIEDebug = UWB_AIInspectorLibrary::GetPIEDebug();
					return Txt(PIEDebug && Holder->GetController() ? PIEDebug->GetBotDisplayName(Holder->GetController()) : Holder->GetName());
				})));
	CardWithHeader(HeaderRow(TEXT("Provoke |"), Swatch(TeamColor(BotTeam), Bot ? EVisibility::Visible : EVisibility::Collapsed), Txt(BotName)), Events);

	// Seed of the draws.
	Card(FString::Printf(TEXT("Seed of the draws | current %d"), Debug->GetSeed()),
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			SNew(SBox).WidthOverride(Step * 24.f)
			[
				SNew(SNumericEntryBox<int32>)
				.Value_Lambda([this]() { return TOptional<int32>(SeedValue); })
				.OnValueCommitted_Lambda([this](int32 NewValue, ETextCommit::Type) { SeedValue = NewValue; })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			MakeButton(TEXT("Apply"), true, FOnClicked::CreateLambda([this]()
			{
				LastMessage = UWB_AIInspectorLibrary::SetSeed(SeedValue);
				bDirty = true;
				return FReply::Handled();
			}))
		]);

	// Presets: save the current configuration, apply a saved one.
	TSharedRef<SVerticalBox> Presets = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text_Lambda([this]() { return Txt(PresetName); })
				.HintText(LOCTEXT("PresetHint", "Preset name (saved as DA_AIDebugPreset_<name>)"))
				.OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type) { PresetName = NewText.ToString(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				MakeButton(TEXT("Save current as preset"), true, FOnClicked::CreateLambda([this]()
				{
					LastMessage = UWB_AIInspectorLibrary::SavePreset(PresetName);
					bDirty = true;
					return FReply::Handled();
				}))
			]
		];
	const TArray<FString> Names = UWB_AIInspectorLibrary::GetPresetNames();
	if (Names.IsEmpty())
	{
		Presets->AddSlot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("NoPreset", "No preset in the preset folder yet.")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))];
	}
	for (const FString& Name : Names)
	{
		Presets->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Txt(Name)).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeButton(TEXT("Apply preset"), true, FOnClicked::CreateLambda([this, Name]()
				{
					LastMessage = UWB_AIInspectorLibrary::ApplyPreset(Name);
					bDirty = true;
					return FReply::Handled();
				}))
			]
		];
	}
	Presets->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)
	[
		SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("PresetGym", "A gym applies a preset when it starts: bApplyAIDebugPreset and AIDebugPreset on its DA_Gym_* (off by default)."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];
	Card(TEXT("Presets"), Presets);
}

// ---- Actions ----

FReply SWB_AIInspectorPanel::OnPlayStop()
{
	if (!GEditor)
	{
		return FReply::Handled();
	}
	// The commands of the editor toolbar themselves: same viewport, same start location and play settings as its Play button.
	const TSharedPtr<FUICommandList> Actions = FPlayWorldCommands::GlobalPlayWorldActions;
	const FPlayWorldCommands& Commands = FPlayWorldCommands::Get();
	if (!Actions.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("AI Inspector: the Play commands of the editor are not ready; use the editor toolbar."));
	}
	else if (GEditor->PlayWorld)
	{
		Actions->ExecuteAction(Commands.StopPlaySession.ToSharedRef());
	}
	else
	{
		Actions->ExecuteAction(Commands.PlayInViewport.ToSharedRef());
	}
	bDirty = true;
	return FReply::Handled();
}

FReply SWB_AIInspectorPanel::OnSelectBot(TWeakObjectPtr<AController> Bot)
{
	if (UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug())
	{
		Debug->SetSelectedBot(Bot.Get());
	}
	bDirty = true;
	return FReply::Handled();
}

FOnClicked SWB_AIInspectorPanel::Act(TFunction<void(UWB_AIDebugSubsystem&)> Action)
{
	return FOnClicked::CreateLambda([this, Action]()
	{
		if (UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug())
		{
			Action(*Debug);
		}
		bDirty = true;
		return FReply::Handled();
	});
}

void SWB_AIInspectorPanel::ApplyGate(const FGameplayTag& GateTag, EWB_AIGateMode Mode)
{
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = SelectedBot.Get();
	if (!Debug || !GateTag.IsValid() || (GateScope != EWB_AIGateScope::All && !Bot))
	{
		return;
	}
	const int32 Team = Bot ? UWB_TeamLibrary::GetTeamOf(Bot->GetPawn()) : -1;
	const float Forced = ForcedValues.FindRef(GateTag);
	Debug->SetGate(GateTag, Mode, GateScope, GateScope == EWB_AIGateScope::Bot ? Bot : nullptr, GateScope == EWB_AIGateScope::Team ? Team : -1, Forced, FMath::RoundToInt(Forced));
	bDirty = true;
}

FReply SWB_AIInspectorPanel::OnSelectPage(EWB_AIInspectorPage NewPage)
{
	Page = NewPage;
	bDirty = true;
	return FReply::Handled();
}

FReply SWB_AIInspectorPanel::OnCopyLog()
{
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	if (Debug && SelectedBot.IsValid())
	{
		FPlatformApplicationMisc::ClipboardCopy(*Debug->ExportBotLogMarkdown(SelectedBot.Get()));
		// A short notice that fades out by itself (no OK to press).
		FNotificationInfo Info(FText::Format(LOCTEXT("LogCopied", "Copied: decision log of {0} (Markdown)"), Txt(Debug->GetBotDisplayName(SelectedBot.Get()))));
		Info.ExpireDuration = 2.f;
		Info.bFireAndForget = true;
		FSlateNotificationManager::Get().AddNotification(Info);
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

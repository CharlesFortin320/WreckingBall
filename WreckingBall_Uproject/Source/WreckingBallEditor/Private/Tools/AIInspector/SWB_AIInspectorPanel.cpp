// Fill out your copyright notice in the Description page of Project Settings.

// AI Inspector: construction, refresh and signatures of the sections, style helpers, actions. The zones are in SWB_AIInspectorPanel_*.cpp.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/AIInspector/SWB_AIInspectorPanelShared.h"


// ---- Construction ----

void SWB_AIInspectorPanel::Construct(const FArguments& InArgs)
{
	// The common style of the WB Tools reads the WB Tools Style setting (missing: the log warns, the toolbar says it, the class values are used).
	FWB_ToolsStyle::Get().Reload();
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

	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Background), 0.f))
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
					SNew(SBox).WidthOverride(Value(&UWB_ToolsStyleProfile::BotListWidth))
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
					SNew(SBox).WidthOverride(Value(&UWB_ToolsStyleProfile::CardColumnWidth))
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
	// A value being typed in the Switches or Tests page keeps its field: the page waits for the end of the input. A click (bForce) has
	// ended the input, and its button keeps the focus: the page is rebuilt.
	if ((bForce || Key != CenterSignature) && (bForce || Page == EWB_AIInspectorPage::Ladder || !CenterBox->HasFocusedDescendants()))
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
		FWB_ToolsStyle::Get().IsProfileMissing() ? 0 : 1);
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

// The style of the panel is the common style of the WB Tools (FWB_ToolsStyle): these helpers only forward to it.

FLinearColor SWB_AIInspectorPanel::Color(FLinearColor UWB_ToolsStyleProfile::* Member) const
{
	return FWB_ToolsStyle::Get().Color(Member);
}

float SWB_AIInspectorPanel::Value(float UWB_ToolsStyleProfile::* Member) const
{
	return FWB_ToolsStyle::Get().Value(Member);
}

FSlateFontInfo SWB_AIInspectorPanel::Font(bool bMono, float PixelSize, FName Typeface) const
{
	return FWB_ToolsStyle::Get().Font(bMono, PixelSize, Typeface);
}

const FSlateBrush* SWB_AIInspectorPanel::Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
{
	return FWB_ToolsStyle::Get().Rounded(Fill, Radius, Outline, OutlineWidth);
}

const FSlateBrush* SWB_AIInspectorPanel::StatusBrush(EWB_AIBranchStatus Status, float Size)
{
	const float Radius = Size * 0.5f;
	switch (Status)
	{
	case EWB_AIBranchStatus::Active:
		return Rounded(Color(&UWB_ToolsStyleProfile::Active), Radius);
	case EWB_AIBranchStatus::Cut:
		// Square with small corners: readable without the color.
		return Rounded(Color(&UWB_ToolsStyleProfile::Cut), Value(&UWB_ToolsStyleProfile::RingWidth));
	case EWB_AIBranchStatus::ConditionFalse:
		return Rounded(FLinearColor::Transparent, Radius, Color(&UWB_ToolsStyleProfile::ConditionFalse), Value(&UWB_ToolsStyleProfile::RingWidth));
	default:
		return Rounded(Color(&UWB_ToolsStyleProfile::NotEvaluated), Radius);
	}
}

const FSlateBrush* SWB_AIInspectorPanel::StrikeBrush()
{
	const float Ring = Value(&UWB_ToolsStyleProfile::RingWidth);
	return FWB_ToolsStyle::Get().Solid(Color(&UWB_ToolsStyleProfile::Cut), FVector2D(Ring, Ring));
}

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
		FWB_ToolsEditorUtils::Report(WBToolIds::AIInspector, FWB_ToolResult::Make(EWB_ToolsStatus::Error,
			TEXT("The Play commands of the editor are not ready; use the editor toolbar.")));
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

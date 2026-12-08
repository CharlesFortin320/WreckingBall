// Fill out your copyright notice in the Description page of Project Settings.

// AI Inspector, Priority ladder: the center column, its rows, hovers and switches, and the page of every switch and coordinator lock.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/AIInspector/SWB_AIInspectorPanelShared.h"

#define LOCTEXT_NAMESPACE "WBAIInspector"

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
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	const TArray<TPair<EWB_AIGateMode, FLinearColor>> Positions = {
		{ EWB_AIGateMode::Auto, Color(&UWB_ToolsStyleProfile::ConditionFalse) },
		{ EWB_AIGateMode::Off, Color(&UWB_ToolsStyleProfile::Cut) },
		{ EWB_AIGateMode::Forced, Color(&UWB_ToolsStyleProfile::Active) } };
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
					const FLinearColor BrushFill = bCurrent ? Fill : (bPressed ? Color(&UWB_ToolsStyleProfile::ActiveBackground)
						: (bHovered ? Color(&UWB_ToolsStyleProfile::ControlBorder) : FLinearColor::Transparent));
					return Rounded(BrushFill, 0.f, (bHovered || bPressed) ? Color(&UWB_ToolsStyleProfile::Active) : FLinearColor::Transparent, (bHovered || bPressed) ? 1.f : 0.f);
				})
				.Padding(Step * 2.f, Step)
				[
					SNew(STextBlock)
					.Text(Txt(ModeLabel(NewMode)))
					.Font(Font(false, Value(&UWB_ToolsStyleProfile::SectionSize)))
					.ColorAndOpacity_Lambda([this, Mode, NewMode]() -> FSlateColor
					{
						return Mode.Get() == NewMode ? Color(&UWB_ToolsStyleProfile::TextOnColor) : Color(&UWB_ToolsStyleProfile::TextSecondary);
					})
				]
			]
		];
		*ButtonHolder = PositionButton;
	}
	return SNew(SBorder)
		.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_ToolsStyleProfile::ControlRadius), Color(&UWB_ToolsStyleProfile::ControlBorder), 1.f))
		.Padding(0.f)
		.ToolTipText_Lambda([this, GateTag]() { return Txt(FString::Printf(TEXT("%s | scope: %s"), *GateTag.ToString(), *UEnum::GetDisplayValueAsText(GateScope).ToString())); })
		[
			Box
		];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeScopeSelector()
{
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("Scope", "Switch scope")).Font(Font(false, Value(&UWB_ToolsStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
	const TArray<TPair<EWB_AIGateScope, FString>> Scopes = {
		{ EWB_AIGateScope::Bot, TEXT("Selected bot") }, { EWB_AIGateScope::Team, TEXT("Its team") }, { EWB_AIGateScope::All, TEXT("All bots") } };
	for (const TPair<EWB_AIGateScope, FString>& Entry : Scopes)
	{
		const EWB_AIGateScope Scope = Entry.Key;
		Box->AddSlot().AutoWidth()
		[
			FWB_ToolsStyle::Get().MakeButton(Txt(Entry.Value), true, FOnClicked::CreateLambda([this, Scope]()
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
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
	const FWB_AIBranchState* Branch = CachedBranch(Index);
	const FString Settings = bCachedGoalkeeper ? TEXT("Settings: DA_SoccerAIProfile > Goalkeeper") : TEXT("Settings: DA_SoccerAIProfile > FieldPlayer");
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
	[
		SNew(STextBlock).Text(Txt(FString::Printf(TEXT("HOVER  %d %s"), Index + 1, Branch ? *Branch->Label : TEXT(""))))
		.Font(Font(false, Value(&UWB_ToolsStyleProfile::SectionSize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
	];
	// Conditions: rebuilt by UpdateLadder only when they change, so the hover stays open.
	Box->AddSlot().AutoHeight()[ConditionBoxes[Index].ToSharedRef()];
	Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
	[
		SNew(STextBlock).AutoWrapText(true).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
		.Text_Lambda([this, Index]()
		{
			const FWB_AIBranchState* Current = CachedBranch(Index);
			return Txt(Current && !Current->Reason.IsEmpty() ? FString::Printf(TEXT("Why: %s"), *Current->Reason) : FString());
		})
	];
	Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
	[
		SNew(STextBlock).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
		SNew(STextBlock).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		.Text_Lambda([this, Index]()
		{
			const FWB_AIBranchState* Current = CachedBranch(Index);
			return Txt(Current && Current->Tag.IsValid() ? FString::Printf(TEXT("Gate: %s | %s"), *Current->Tag.ToString(), ModeLabel(Current->GateMode))
				: FString(TEXT("Gate: none (no switch on this branch)")));
		})
	];
	Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
	[
		SNew(STextBlock).Text(Txt(Settings)).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
	];
	return SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::SurfaceRaised), Value(&UWB_ToolsStyleProfile::CardRadius), Color(&UWB_ToolsStyleProfile::Active), 1.f))
		.Padding(Step * 3.5f, Step * 3.f)
		[
			SNew(SBox).MaxDesiredWidth(Value(&UWB_ToolsStyleProfile::CardColumnWidth) * 1.5f)[Box]
		];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeLadderRow(int32 Index)
{
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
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
			return Rounded(CachedStatus(Index) == EWB_AIBranchStatus::Active ? Color(&UWB_ToolsStyleProfile::ActiveBackground) : FLinearColor::Transparent, 0.f);
		})
		.Padding(0.f)
		.ToolTip(SNew(SToolTip).BorderImage(Rounded(FLinearColor::Transparent, 0.f))[MakeHover(Index)])
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(Value(&UWB_ToolsStyleProfile::ActiveStripeWidth))
				[
					SNew(SBorder).BorderImage_Lambda([this, Index]()
					{
						return Rounded(CachedStatus(Index) == EWB_AIBranchStatus::Active ? Color(&UWB_ToolsStyleProfile::Active) : FLinearColor::Transparent, 0.f);
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(Value(&UWB_ToolsStyleProfile::LadderRowPaddingH) - Value(&UWB_ToolsStyleProfile::ActiveStripeWidth),
				Value(&UWB_ToolsStyleProfile::LadderRowPaddingV))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 3.f, 0.f)
				[
					SNew(SBox).WidthOverride(Step * 6.f)
					[
						SNew(STextBlock).Text(Txt(FString::FromInt(Index + 1))).Justification(ETextJustify::Right)
						.Font(Font(true, Value(&UWB_ToolsStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextDim))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 3.f, 0.f)
				[
					MakeStateShape(TAttribute<EWB_AIBranchStatus>::CreateLambda([this, Index]() { return CachedStatus(Index); }), Value(&UWB_ToolsStyleProfile::StateShapeSize))
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(Txt(Label))
						.Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("SemiBold")))
						.ColorAndOpacity_Lambda([this, Index]() -> FSlateColor
						{
							switch (CachedStatus(Index))
							{
							case EWB_AIBranchStatus::Active:       return FLinearColor::White;
							case EWB_AIBranchStatus::Cut:          return Color(&UWB_ToolsStyleProfile::Cut);
							case EWB_AIBranchStatus::NotEvaluated: return Color(&UWB_ToolsStyleProfile::TextDim);
							default:                               return Color(&UWB_ToolsStyleProfile::ConditionFalseTitle);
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
						.Font(Font(false, Value(&UWB_ToolsStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
		.HeightOverride(Value(&UWB_ToolsStyleProfile::LadderExpandHeight))
		.Visibility_Lambda([this, Index]() { return ActiveRootIndex() == Index ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBorder)
			.BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::ActiveBackground), 0.f))
			.Padding(Step * 18.5f, Step, Step * 4.f, Step * 2.f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[ExpandBoxes.Last().ToSharedRef()]
			]
		]
	];
	Row->AddSlot().AutoHeight()
	[
		SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::RowSeparator), 0.f))]
	];
	return Row;
}

bool SWB_AIInspectorPanel::UpdateLadder()
{
	bool bChanged = false;
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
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
				SNew(STextBlock).Text(LOCTEXT("NoCondition", "No condition: runs when every branch before it fails.")).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::ConditionFalseTitle))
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
				.ColorAndOpacity(Condition.bPassed ? Color(&UWB_ToolsStyleProfile::ConditionTrue) : Color(&UWB_ToolsStyleProfile::ConditionFalseTitle))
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
				Sub->AddSlot().AutoHeight().Padding(Depth * Value(&UWB_ToolsStyleProfile::IndentPerLevel), Step * 0.75f, 0.f, Step * 0.75f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.5f, 0.f)
					[
						MakeStateShape(Status, Value(&UWB_ToolsStyleProfile::StateShapeSize))
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).AutoWrapText(true)
						.Text(Txt(Reason.IsEmpty() ? Label : FString::Printf(TEXT("%s  -  %s"), *Label, *Reason)))
						.Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("SemiBold")))
						.ColorAndOpacity(Status == EWB_AIBranchStatus::Active ? FLinearColor::White : Color(&UWB_ToolsStyleProfile::ConditionFalseTitle))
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
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	if (!Debug)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, Step * 10.f)
		[
			SNew(STextBlock).Text(LOCTEXT("NoPIE", "Start PIE to inspect bots (Play button above).")).Justification(ETextJustify::Center)
			.Font(Font(false, Value(&UWB_ToolsStyleProfile::TitleSize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	AController* Bot = SelectedBot.Get();
	if (!Bot)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, Step * 10.f)
		[
			SNew(STextBlock).AutoWrapText(true).Justification(ETextJustify::Center)
			.Text(LOCTEXT("NoBot", "No bot: BT_FieldPlayer runs on the field places of the 4v4 (bUseFieldPlayerBehaviorTree on the bot controller); a goalkeeper bot shows once it plays."))
			.Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
		return;
	}

	// Header: bot name, root, legend of the shapes.
	TSharedRef<SWrapBox> Legend = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(CenterBox, Value(&UWB_ToolsStyleProfile::BotListWidth)); }).InnerSlotPadding(FVector2D(Step * 3.f, Step));
	const TArray<TPair<EWB_AIBranchStatus, FString>> LegendItems = {
		{ EWB_AIBranchStatus::Active, TEXT("active") }, { EWB_AIBranchStatus::ConditionFalse, TEXT("condition false") },
		{ EWB_AIBranchStatus::Cut, TEXT("cut (debug)") }, { EWB_AIBranchStatus::NotEvaluated, TEXT("not evaluated") } };
	for (const TPair<EWB_AIBranchStatus, FString>& Item : LegendItems)
	{
		Legend->AddSlot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 1.5f, 0.f)[MakeStateShape(Item.Key, Step * 2.5f)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(Txt(Item.Value)).Font(Font(false, Value(&UWB_ToolsStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))]
		];
	}
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.f, 0.f, Step * 3.f, 0.f)
		[
			SNew(STextBlock).Text(Txt(Debug->GetBotDisplayName(Bot))).Font(Font(false, Value(&UWB_ToolsStyleProfile::BotNameSize), TEXT("Bold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.f, 0.f, Step * 3.f, Step * 0.5f)
		[
			SNew(STextBlock)
			.Text(bCachedGoalkeeper ? LOCTEXT("RootGoalkeeper", "Priority ladder | goalkeeper brain (AI.Keeper.*)") : LOCTEXT("Root", "Priority ladder | root BT_FieldPlayer"))
			.Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
			SNew(STextBlock).Text(LOCTEXT("NoLadder", "No decision yet: the bot has not evaluated its brain.")).Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize)))
			.ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
	}
	// No active branch: the room of the unfolded branch stays, so the ladder keeps its size.
	Ladder->AddSlot().AutoHeight()
	[
		SNew(SBox)
		.HeightOverride(Value(&UWB_ToolsStyleProfile::LadderExpandHeight))
		.Visibility_Lambda([this]() { return ActiveRootIndex() == INDEX_NONE ? EVisibility::Visible : EVisibility::Collapsed; })
	];
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[FWB_ToolsStyle::Get().MakeCard(Ladder)];
	CenterBox->AddSlot().AutoHeight()[MakeLog()];
}

void SWB_AIInspectorPanel::BuildSwitchesPage(UWB_AIDebugSubsystem* Debug)
{
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
	AController* Bot = SelectedBot.Get();
	UGameplayTagsManager& Tags = UGameplayTagsManager::Get();

	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 3.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("SwitchesTitle", "Switches and coordinator locks")).Font(Font(false, Value(&UWB_ToolsStyleProfile::BotNameSize), TEXT("Bold")))
			.ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(Txt(Bot ? FString::Printf(TEXT("positions read for %s"), *Debug->GetBotDisplayName(Bot)) : FString(TEXT("no bot selected"))))
			.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		]
	];
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeScopeSelector()];
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
	[
		SNew(STextBlock).AutoWrapText(true)
		.Text(LOCTEXT("SwitchesHelp", "Off on a parent cuts its children. Forced: type the value first (measure: value; draw: option number from 0; Band 1-3, Task 1-4, Tokens: count; Target: enemy number; goalkeeper Threat and AtPost: 1 yes / 0 no), then click Forced. AI.Keeper.*: the goalkeeper brain (a Forced branch runs first whenever it can)."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(Depth * Value(&UWB_ToolsStyleProfile::IndentPerLevel), 0.f, Step * 2.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(Txt(Parts.Num() > 0 ? Parts.Last() : GateTag.ToString())).ToolTipText(Txt(FString::Printf(TEXT("%s\n%s"), *GateTag.ToString(), *Comment)))
						.Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), GateTag == RootTag ? TEXT("Bold") : TEXT("SemiBold")))
						.ColorAndOpacity(Mode == EWB_AIGateMode::Off ? Color(&UWB_ToolsStyleProfile::Cut)
							: (Mode == EWB_AIGateMode::Forced ? Color(&UWB_ToolsStyleProfile::Active) : Color(&UWB_ToolsStyleProfile::TextPrimary)))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).AutoWrapText(true).Text(Txt(Hint.IsEmpty() ? Comment : FString::Printf(TEXT("%s  [%s]"), *Comment, *Hint)))
						.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
			Rows->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::RowSeparator), 0.f))]];
		}
		CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[FWB_ToolsStyle::Get().MakeCard(Rows)];
	}
}

#undef LOCTEXT_NAMESPACE

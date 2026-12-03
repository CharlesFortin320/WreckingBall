// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"

#include "AI/Debug/WB_AIDebugStyleProfile.h"
#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/Debug/WB_AIDebugTags.h"
#include "AI/Team/WB_TeamCoordinatorComponent.h"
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
	Rebuild();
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
	if (bInPIE && InCurrentTime >= NextSlowRefresh)
	{
		NextSlowRefresh = InCurrentTime + Interval;
		bDirty = true;
	}
	if (bEventDirty && InCurrentTime >= NextEventRebuild)
	{
		bDirty = true;
	}
	if (bDirty)
	{
		bDirty = false;
		bEventDirty = false;
		NextEventRebuild = InCurrentTime + Interval;
		NextSlowRefresh = InCurrentTime + Interval;
		Rebuild();
		// The timer runs after the layout pass of this frame: without a prepass, the new widgets would be painted once with no size
		// (every text piled up at the top left, no background), the flicker seen in PIE.
		SlatePrepass(GetPrepassLayoutScaleMultiplier());
	}
	return EActiveTimerReturnType::Continue;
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

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeButton(const FString& Label, bool bEnabled, FOnClicked OnClicked, bool bChosen, TOptional<FLinearColor> TextColor)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	return SNew(SBox)
		.MinDesiredHeight(Value(&UWB_AIDebugStyleProfile::MinClickHeight))
		[
			SNew(SButton)
			.IsEnabled(bEnabled)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked(OnClicked)
			.ContentPadding(0.f)
			[
				SNew(SBorder)
				.BorderImage(Rounded(bChosen ? Color(&UWB_AIDebugStyleProfile::Active) : Color(&UWB_AIDebugStyleProfile::SurfaceRaised),
					Value(&UWB_AIDebugStyleProfile::ControlRadius), Color(&UWB_AIDebugStyleProfile::ControlBorder), 1.f))
				.Padding(Step * 3.f, Step * 1.5f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(Txt(Label))
					.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize), bChosen ? TEXT("SemiBold") : TEXT("Regular")))
					.ColorAndOpacity(bChosen ? Color(&UWB_AIDebugStyleProfile::TextOnColor)
						: (!bEnabled ? Color(&UWB_AIDebugStyleProfile::TextDim) : TextColor.Get(Color(&UWB_AIDebugStyleProfile::TextPrimary))))
				]
			]
		];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeStateShape(EWB_AIBranchStatus Status, float Size)
{
	const float Radius = Size * 0.5f;
	const FSlateBrush* Brush = nullptr;
	switch (Status)
	{
	case EWB_AIBranchStatus::Active:
		Brush = Rounded(Color(&UWB_AIDebugStyleProfile::Active), Radius);
		break;
	case EWB_AIBranchStatus::Cut:
		// Square with small corners: readable without the color.
		Brush = Rounded(Color(&UWB_AIDebugStyleProfile::Cut), Value(&UWB_AIDebugStyleProfile::RingWidth));
		break;
	case EWB_AIBranchStatus::ConditionFalse:
		Brush = Rounded(FLinearColor::Transparent, Radius, Color(&UWB_AIDebugStyleProfile::ConditionFalse), Value(&UWB_AIDebugStyleProfile::RingWidth));
		break;
	default:
		Brush = Rounded(Color(&UWB_AIDebugStyleProfile::NotEvaluated), Radius);
		break;
	}
	return SNew(SBox).WidthOverride(Size).HeightOverride(Size)[SNew(SBorder).BorderImage(Brush)];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeSwitch(EWB_AIGateMode Mode, const FGameplayTag& GateTag)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	const TArray<TPair<EWB_AIGateMode, FLinearColor>> Positions = {
		{ EWB_AIGateMode::Auto, Color(&UWB_AIDebugStyleProfile::ConditionFalse) },
		{ EWB_AIGateMode::Off, Color(&UWB_AIDebugStyleProfile::Cut) },
		{ EWB_AIGateMode::Forced, Color(&UWB_AIDebugStyleProfile::Active) } };
	// A switch acts at the scope chosen in the panel; without a selected bot, only the All scope can act.
	const bool bEnabled = GateTag.IsValid() && (GateScope == EWB_AIGateScope::All || SelectedBot.IsValid());
	for (const TPair<EWB_AIGateMode, FLinearColor>& Position : Positions)
	{
		const bool bChosen = Position.Key == Mode;
		const EWB_AIGateMode NewMode = Position.Key;
		Box->AddSlot().AutoWidth()
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(0.f)
			.IsEnabled(bEnabled)
			.OnClicked_Lambda([this, GateTag, NewMode]()
			{
				ApplyGate(GateTag, NewMode);
				return FReply::Handled();
			})
			[
				SNew(SBorder)
				.BorderImage(Rounded(bChosen ? Position.Value : FLinearColor::Transparent, 0.f))
				.Padding(Step * 2.f, Step)
				[
					SNew(STextBlock)
					.Text(Txt(ModeLabel(Position.Key)))
					.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SectionSize)))
					.ColorAndOpacity(bChosen ? Color(&UWB_AIDebugStyleProfile::TextOnColor) : Color(&UWB_AIDebugStyleProfile::TextSecondary))
				]
			]
		];
	}
	return SNew(SBorder)
		.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_AIDebugStyleProfile::ControlRadius), Color(&UWB_AIDebugStyleProfile::ControlBorder), 1.f))
		.Padding(0.f)
		.ToolTipText(Txt(FString::Printf(TEXT("%s | scope: %s"), *GateTag.ToString(), *UEnum::GetDisplayValueAsText(GateScope).ToString())))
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

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeHover(int32 Number, const FWB_AIBranchState& Branch, const FWB_AIDecisionSnapshot& Snapshot)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
	[
		SNew(STextBlock).Text(Txt(FString::Printf(TEXT("HOVER  %d %s"), Number, *Branch.Label)))
		.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SectionSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];
	if (Branch.Conditions.IsEmpty())
	{
		Box->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Text(LOCTEXT("NoCondition", "No condition: runs when every branch before it fails.")).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle))
		];
	}
	for (const FWB_AIConditionReport& Condition : Branch.Conditions)
	{
		Box->AddSlot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(Txt(FString::Printf(TEXT("%s %s (read: %s)"), Condition.bPassed ? TEXT("✓") : TEXT("✗"), *Condition.Label, *Condition.ReadValue)))
			.Font(Font(true, Small))
			.ColorAndOpacity(Condition.bPassed ? Color(&UWB_AIDebugStyleProfile::ConditionTrue) : Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle))
		];
	}
	const UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
	const double Age = World && Branch.EvalTime > 0.0 ? World->GetTimeSeconds() - Branch.EvalTime : 0.0;
	const TArray<FString> Lines = {
		FString::Printf(TEXT("Last evaluation: %s, %.1f s ago"), TriggerLabel(Snapshot.Trigger), Age),
		FString::Printf(TEXT("Gate: %s | %s"), *Branch.Tag.ToString(), ModeLabel(Branch.GateMode)),
		TEXT("Settings: DA_SoccerAIProfile > FieldPlayer") };
	for (const FString& Line : Lines)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
		[
			SNew(STextBlock).Text(Txt(Line)).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
	}
	return SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::SurfaceRaised), Value(&UWB_AIDebugStyleProfile::CardRadius), Color(&UWB_AIDebugStyleProfile::Active), 1.f))
		.Padding(Step * 3.5f, Step * 3.f)
		[
			Box
		];
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeLadderRow(int32 Number, const FWB_AIBranchState& Branch, const FWB_AIDecisionSnapshot& Snapshot, bool bExpand)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const bool bActive = Branch.Status == EWB_AIBranchStatus::Active;
	const bool bCut = Branch.Status == EWB_AIBranchStatus::Cut;
	FLinearColor TitleColor = Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle);
	if (bActive)
	{
		TitleColor = FLinearColor::White;
	}
	else if (bCut)
	{
		TitleColor = Color(&UWB_AIDebugStyleProfile::Cut);
	}
	else if (Branch.Status == EWB_AIBranchStatus::NotEvaluated)
	{
		TitleColor = Color(&UWB_AIDebugStyleProfile::TextDim);
	}

	TSharedRef<STextBlock> Title = SNew(STextBlock)
		.Text(Txt(Branch.Label))
		.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold")))
		.ColorAndOpacity(TitleColor)
		.StrikeBrush(bCut ? StrikeBrush() : nullptr);

	TSharedRef<SVerticalBox> Row = SNew(SVerticalBox);
	Row->AddSlot().AutoHeight()
	[
		SNew(SBorder)
		.BorderImage(Rounded(bActive ? Color(&UWB_AIDebugStyleProfile::ActiveBackground) : FLinearColor::Transparent, 0.f))
		.Padding(0.f)
		.ToolTip(SNew(SToolTip).BorderImage(Rounded(FLinearColor::Transparent, 0.f))[MakeHover(Number, Branch, Snapshot)])
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(Value(&UWB_AIDebugStyleProfile::ActiveStripeWidth))
				[
					SNew(SBorder).BorderImage(Rounded(bActive ? Color(&UWB_AIDebugStyleProfile::Active) : FLinearColor::Transparent, 0.f))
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
						SNew(STextBlock).Text(Txt(FString::FromInt(Number))).Justification(ETextJustify::Right)
						.Font(Font(true, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextDim))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 3.f, 0.f)
				[
					MakeStateShape(Branch.Status, Value(&UWB_AIDebugStyleProfile::StateShapeSize))
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Title]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
					[
						SNew(STextBlock).Text(Txt(Branch.Reason)).AutoWrapText(true)
						.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeSwitch(Branch.GateMode, Branch.Tag)
				]
			]
		]
	];

	if (bExpand)
	{
		// Only the active branch unfolds, down to the final decision.
		TSharedRef<SVerticalBox> Sub = SNew(SVerticalBox);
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
		for (const FWB_AIBranchState& Deep : Snapshot.ActivePath)
		{
			AddSubRow(FMath::Max(0, Deep.Depth - 1), Deep.Status, Deep.Label, Deep.Reason);
		}
		AddSubRow(Snapshot.ActivePath.Num(), EWB_AIBranchStatus::Active, Snapshot.ActiveTask, FString());
		Row->AddSlot().AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::ActiveBackground), 0.f))
			.Padding(Step * 18.5f, Step, Step * 4.f, Step * 3.5f)
			[
				Sub
			]
		];
	}
	Row->AddSlot().AutoHeight()
	[
		SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::RowSeparator), 0.f))]
	];
	return Row;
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
			.IsChecked(HiddenLogKinds.Contains(Kind) ? ECheckBoxState::Unchecked : ECheckBoxState::Checked)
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
				bDirty = true;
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

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[Header];
	Box->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]];
	if (Debug && Bot)
	{
		TArray<FWB_AILogEntry> Entries = Debug->GetBotLog(Bot);
		for (int32 Index = Entries.Num() - 1; Index >= 0; --Index)
		{
			const FWB_AILogEntry& Entry = Entries[Index];
			if (HiddenLogKinds.Contains(Entry.Kind))
			{
				continue;
			}
			Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 1.5f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 3.f, 0.f)
				[
					SNew(SBox).WidthOverride(Step * 14.f)[SNew(STextBlock).Text(Txt(FormatClock(Entry.Time))).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextDim))]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step * 3.f, 0.f)
				[
					SNew(SBox).WidthOverride(Step * 14.f)[SNew(STextBlock).Text(Txt(KindLabel(Entry.Kind))).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::Link))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(STextBlock).Text(Txt(Entry.Text)).AutoWrapText(true).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::ConditionFalseTitle))
				]
			];
		}
	}
	return MakeCardFrame(Box);
}

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeCardBlock(const FString& Title, const TArray<TPair<FString, FString>>& Rows)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 2.f)
	[
		SNew(STextBlock).Text(Txt(Title)).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
	];
	Box->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]];
	for (const TPair<FString, FString>& Row : Rows)
	{
		Box->AddSlot().AutoHeight().Padding(Step * 3.f, Step * 1.5f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock).Text(Txt(Row.Key)).Font(Font(true, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock).Text(Txt(Row.Value)).Justification(ETextJustify::Right)
				.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("Medium"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
			]
		];
	}
	return MakeCardFrame(Box);
}

// ---- Build ----

void SWB_AIInspectorPanel::Rebuild()
{
	// The selection lives in the runtime (camera Selected bot, labels, layers, God View click): the first field bot by default.
	SelectedBot.Reset();
	if (UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug())
	{
		if (!Debug->GetSelectedBot())
		{
			const TArray<AController*> AllBots = Debug->GetFieldBots(-1);
			if (AllBots.Num() > 0)
			{
				Debug->SetSelectedBot(AllBots[0]);
			}
		}
		SelectedBot = Debug->GetSelectedBot();
	}
	BuildToolbar();
	BuildBotList();
	// A value being typed in the Switches or Tests page keeps its field: the page waits for the end of the input.
	if (Page == EWB_AIInspectorPage::Ladder || !CenterBox->HasFocusedDescendants())
	{
		BuildCenter();
	}
	BuildCard();
}

void SWB_AIInspectorPanel::BuildToolbar()
{
	ToolbarBox->ClearChildren();
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const float Small = Value(&UWB_AIDebugStyleProfile::SmallSize);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	const UWB_AIDebugStyleProfile* Configured = GetDefault<UWB_ToolsDeveloperSettings>()->AIDebugStyle.Get();

	TSharedRef<SWrapBox> Bar = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(ToolbarBox, Value(&UWB_AIDebugStyleProfile::SpacingStep) * 10.f); }).InnerSlotPadding(FVector2D(Step * 3.f, Step * 2.f));
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(STextBlock).Text(LOCTEXT("Title", "WB Tools > Debug > AI Inspector"))
		.Font(Font(false, Value(&UWB_AIDebugStyleProfile::TitleSize), TEXT("Bold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
	];
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_AIDebugStyleProfile::ControlRadius), Color(&UWB_AIDebugStyleProfile::Border), 1.f))
		.Padding(Step * 2.f, Step)
		[
			SNew(STextBlock).Text(Txt(Debug ? FString::Printf(TEXT("%s | seed %d"), *UWB_AIInspectorLibrary::GetSessionText(), Debug->GetSeed()) : FString(TEXT("No PIE"))))
			.Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		]
	];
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
		const TArray<AController*> AllBots = Debug->GetFieldBots(-1);
		bool bAllPaused = AllBots.Num() > 0;
		bool bAnyPaused = false;
		for (AController* FieldBot : AllBots)
		{
			bAllPaused &= Debug->IsBotPaused(FieldBot);
			bAnyPaused |= Debug->IsBotPaused(FieldBot);
		}
		const bool bBotPaused = Bot && Debug->IsBotPaused(Bot);
		TWeakObjectPtr<AController> WeakBot = Bot;

		// Pause and step: every bot, or the selected one.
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
					for (AController* FieldBot : D.GetFieldBots(-1))
					{
						D.StepBot(FieldBot);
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

		// Cameras.
		TSharedRef<SHorizontalBox> Cameras = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("Camera", "Camera")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
			];
		const TArray<TPair<EWB_AIDebugCamera, FString>> CameraList = {
			{ EWB_AIDebugCamera::Ball, TEXT("Ball") }, { EWB_AIDebugCamera::Player1, TEXT("P1") },
			{ EWB_AIDebugCamera::SelectedBot, TEXT("Selected bot") }, { EWB_AIDebugCamera::GodView, TEXT("God View") } };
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
		for (int32 Index = 0; Index <= static_cast<int32>(EWB_AIDebugLayer::Tokens); ++Index)
		{
			LayersOn += Debug->IsLayerOn(static_cast<EWB_AIDebugLayer>(Index)) ? 1 : 0;
		}
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			MakeButton(FString::Printf(TEXT("3D layers (%d)"), LayersOn), true,
				FOnClicked::CreateLambda([this]() { bShowLayers = !bShowLayers; bDirty = true; return FReply::Handled(); }), bShowLayers)
		];
	}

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
		for (int32 Index = 0; Index <= static_cast<int32>(EWB_AIDebugLayer::Tokens); ++Index)
		{
			const EWB_AIDebugLayer Layer = static_cast<EWB_AIDebugLayer>(Index);
			Layers->AddSlot().VAlign(VAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked(Debug->IsLayerOn(Layer) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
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
		auto AddRow = [&](const FString& Name, const FString& Summary, bool bSelected, bool bSelectable, TWeakObjectPtr<AController> Bot)
		{
			// Solo / Mute: field bots only (humans and goalkeepers are out of the field AI).
			const bool bSolo = Bot.IsValid() && Debug->GetSoloBot() == Bot.Get();
			const bool bMuted = Bot.IsValid() && Debug->IsBotMuted(Bot.Get());
			FOnClicked OnSolo = Act([Bot, bSolo](UWB_AIDebugSubsystem& D) { D.SetSolo(bSolo ? nullptr : Bot.Get()); });
			FOnClicked OnMute = Act([Bot, bMuted](UWB_AIDebugSubsystem& D) { D.SetBotMuted(Bot.Get(), !bMuted); });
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
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Text(Txt(Summary)).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step, 0.f)[MakeButton(TEXT("S"), Bot.IsValid(), OnSolo, bSolo)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)[MakeButton(TEXT("M"), Bot.IsValid(), OnMute, bMuted)]
				];
			if (bSelectable)
			{
				Content = SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
					.OnClicked(FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnSelectBot, Bot))[Content];
			}
			Rows->AddSlot().AutoHeight()[Content];
			Rows->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::RowSeparator), 0.f))]];
		};

		for (AController* Bot : Debug->GetFieldBots(Team))
		{
			const FWB_AIDecisionSnapshot Snapshot = Debug->GetBotSnapshot(Bot);
			FString Summary = Snapshot.ActiveChain.IsEmpty() ? FString(TEXT("-")) : Snapshot.ActiveChain;
			if (Debug->IsBotMuted(Bot))
			{
				Summary += TEXT(" | muted");
			}
			else if (Debug->IsBotPaused(Bot))
			{
				Summary += TEXT(" | paused");
			}
			AddRow(Debug->GetBotDisplayName(Bot), Summary, SelectedBot.Get() == Bot, true, Bot);
		}
		// Humans of the field: their band, no decision.
		if (const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(UWB_AIInspectorLibrary::GetPIEWorld(), Team))
		{
			for (const FWB_FieldMemberState& State : Coordinator->GetFieldMemberStates())
			{
				if (!State.bIsBot && State.Member)
				{
					AddRow(FString::Printf(TEXT("%s | human"), *State.Member->GetName()), FString::Printf(TEXT("Band %s"), *BandLabel(State.AssignedBand)), false, false, nullptr);
				}
			}
		}
		for (const FWB_AIInspectorGoalkeeper& Goalkeeper : Goalkeepers)
		{
			if (Goalkeeper.TeamIndex == Team && Goalkeeper.Pawn)
			{
				AddRow(FString::Printf(TEXT("Goalkeeper%s"), Goalkeeper.bHuman ? TEXT(" | human") : TEXT("")), TEXT("Read only"), false, false, nullptr);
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
		SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("MixingNote", "S: Solo (every other field bot muted). M: Mute (the bot is paused). Goalkeepers are out of the field AI, read only."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];
}

void SWB_AIInspectorPanel::BuildCenter()
{
	CenterBox->ClearChildren();
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	if (!Debug)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, Step * 10.f)
		[
			SNew(STextBlock).Text(LOCTEXT("NoPIE", "Start PIE to inspect bots.")).Justification(ETextJustify::Center)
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
			.Text(LOCTEXT("NoBot", "No field bot: BT_FieldPlayer runs on the field places of the 4v4 (bUseFieldPlayerBehaviorTree on the bot controller)."))
			.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
		return;
	}
	const FWB_AIDecisionSnapshot Snapshot = Debug->GetBotSnapshot(Bot);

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
			SNew(STextBlock).Text(LOCTEXT("Root", "Priority ladder | root BT_FieldPlayer")).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[Legend]
	];

	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeScopeSelector()];

	TSharedRef<SVerticalBox> Ladder = SNew(SVerticalBox);
	for (int32 Index = 0; Index < Snapshot.RootBranches.Num(); ++Index)
	{
		const FWB_AIBranchState& Branch = Snapshot.RootBranches[Index];
		Ladder->AddSlot().AutoHeight()[MakeLadderRow(Index + 1, Branch, Snapshot, Branch.Status == EWB_AIBranchStatus::Active)];
	}
	CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeCardFrame(Ladder)];
	CenterBox->AddSlot().AutoHeight()[MakeLog()];
}

void SWB_AIInspectorPanel::BuildCard()
{
	RightBox->ClearChildren();
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = SelectedBot.Get();
	if (!Debug || !Bot)
	{
		return;
	}
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	const FWB_AIBotCard Card = Debug->GetBotCard(Bot);
	RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeSectionTitle(TEXT("Bot card"))];

	const FString Target = Card.Target ? FString::Printf(TEXT("%s | %.1f m"), *Card.Target->GetName(), Card.TargetDistance / 100.f) : FString(TEXT("-"));
	RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
	[
		MakeCardBlock(TEXT("Identity"), {
			{ TEXT("Band"), BandLabel(Card.Band) },
			{ TEXT("Role / task"), Card.Task.IsEmpty() ? FString(TEXT("-")) : Card.Task },
			{ TEXT("Mode"), FString::Printf(TEXT("%s | %s"), *Card.Mode, *ZoneLabel(Card.Zone)) },
			{ TEXT("Target"), Target } })
	];
	RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
	[
		MakeCardBlock(TEXT("State"), {
			{ TEXT("Energy"), FString::Printf(TEXT("%.0f %%"), Card.Energy * 100.f) },
			{ TEXT("Sprint allowed"), Card.bSprintAllowed ? TEXT("yes") : TEXT("no") },
			{ TEXT("ThrowContext"), Card.ThrowContext.IsEmpty() ? FString(TEXT("-")) : Card.ThrowContext },
			{ TEXT("Destruction tokens (team)"), FString::Printf(TEXT("%d / %d"), Card.TeamTokensUsed, Card.TeamTokensMax) },
			{ TEXT("Paused"), Card.bMuted ? TEXT("muted") : (Card.bPaused ? TEXT("yes") : TEXT("no")) },
			{ TEXT("Solo"), Card.bSolo ? TEXT("yes") : TEXT("no") } })
	];

	// Measures of lot 3: last value of each, "not computed" for the ones the bot did not need yet.
	const TArray<FGameplayTag> MeasureTags = {
		WBAITags::MeasureEnemyGoalCoverage(), WBAITags::MeasureOwnGoalCoverage(), WBAITags::MeasureBlockedShotLines(), WBAITags::MeasureWallAheadRatio(),
		WBAITags::MeasureCarrierPressure(), WBAITags::MeasurePassTarget(), WBAITags::MeasureNearestEnemyDist(), WBAITags::MeasureTargetDist(),
		WBAITags::MeasureGoalDist(), WBAITags::MeasureCarrierToOwnGoalDist(), WBAITags::MeasurePathVsWall(), WBAITags::MeasureEnemyGoalSeen(),
		WBAITags::MeasurePassLineObject(), WBAITags::MeasureShieldThief() };
	const TArray<FWB_AIMeasureRecord> Records = Debug->GetBotMeasures(Bot);
	TArray<TPair<FString, FString>> MeasureRows;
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
		MeasureRows.Add({ Name, Shown });
	}
	RightBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[MakeCardBlock(TEXT("Measures (lot 3)"), MeasureRows)];

	FWB_AIDrawRecord Draw;
	TArray<TPair<FString, FString>> DrawRows;
	if (Debug->GetBotLastDraw(Bot, Draw))
	{
		FString Name = Draw.Tag.ToString();
		Name.Split(TEXT("."), nullptr, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		FString Weights;
		for (int32 Index = 0; Index < Draw.Weights.Num(); ++Index)
		{
			Weights += (Index > 0 ? TEXT(" / ") : TEXT("")) + FString::SanitizeFloat(Draw.Weights[Index]);
		}
		const UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
		DrawRows = {
			{ Name, Draw.Options.IsValidIndex(Draw.ResultIndex) ? Draw.Options[Draw.ResultIndex] : FString(TEXT("-")) },
			{ TEXT("Weights"), Weights },
			{ TEXT("Value drawn"), Draw.Rolled >= 0.f ? FString::Printf(TEXT("%.2f"), Draw.Rolled) : FString(ModeLabel(Draw.GateMode)) },
			{ TEXT("Ago"), FString::Printf(TEXT("%.1f s"), World ? World->GetTimeSeconds() - Draw.Time : 0.0) } };
	}
	else
	{
		DrawRows = { { TEXT("No draw yet"), TEXT("-") } };
	}
	RightBox->AddSlot().AutoHeight()[MakeCardBlock(TEXT("Last draw"), DrawRows)];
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
		.Text(LOCTEXT("SwitchesHelp", "Off on a parent cuts its children. Forced: type the value first (measure: value; draw: option number from 0; Band 1-3, Task 1-4, Tokens: count; Target: enemy number), then click Forced."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];

	const TArray<FString> Roots = { TEXT("AI.Branch"), TEXT("AI.Measure"), TEXT("AI.Draw"), TEXT("AI.Coord") };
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
			const bool bHasValue = !bBranches && GateTag != RootTag && !GateTag.ToString().EndsWith(TEXT("WallMemory"));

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

	auto Card = [&](const FString& Title, TSharedRef<SWidget> Body)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
		[
			MakeCardFrame(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(Step * 3.f, Step * 2.f)
				[
					SNew(STextBlock).Text(Txt(Title)).Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextPrimary))
				]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Border), 0.f))]]
				+ SVerticalBox::Slot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[Body])
		];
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
	Card(Bot ? FString::Printf(TEXT("Provoke | %s"), *Debug->GetBotDisplayName(Bot)) : FString(TEXT("Provoke | no bot selected")), Events);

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
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

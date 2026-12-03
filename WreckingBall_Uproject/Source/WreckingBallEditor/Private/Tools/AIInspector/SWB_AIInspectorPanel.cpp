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
			Pinned->bDirty = true;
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
	if (bInPIE && InCurrentTime >= NextSlowRefresh)
	{
		NextSlowRefresh = InCurrentTime + GetDefault<UWB_ToolsDeveloperSettings>()->AIInspectorRefreshInterval;
		bDirty = true;
	}
	if (bDirty)
	{
		bDirty = false;
		Rebuild();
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

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeButton(const FString& Label, bool bEnabled, FOnClicked OnClicked, bool bChosen)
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
					.ColorAndOpacity(bChosen ? Color(&UWB_AIDebugStyleProfile::TextOnColor) : (bEnabled ? Color(&UWB_AIDebugStyleProfile::TextPrimary) : Color(&UWB_AIDebugStyleProfile::TextDim)))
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

TSharedRef<SWidget> SWB_AIInspectorPanel::MakeSwitch(EWB_AIGateMode Mode)
{
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	const TArray<TPair<EWB_AIGateMode, FLinearColor>> Positions = {
		{ EWB_AIGateMode::Auto, Color(&UWB_AIDebugStyleProfile::ConditionFalse) },
		{ EWB_AIGateMode::Off, Color(&UWB_AIDebugStyleProfile::Cut) },
		{ EWB_AIGateMode::Forced, Color(&UWB_AIDebugStyleProfile::Active) } };
	for (const TPair<EWB_AIGateMode, FLinearColor>& Position : Positions)
	{
		const bool bChosen = Position.Key == Mode;
		Box->AddSlot().AutoWidth()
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
		];
	}
	// The switches act from lot 4 of the tools devis: shown, not clickable yet.
	return SNew(SBorder)
		.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_AIDebugStyleProfile::ControlRadius), Color(&UWB_AIDebugStyleProfile::ControlBorder), 1.f))
		.Padding(0.f)
		.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.55f))
		.ToolTipText(LOCTEXT("SwitchLater", "Switch: lot 4 of the AI debug tools (use WB.AI.Gate meanwhile)."))
		[
			Box
		];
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
					MakeSwitch(Branch.GateMode)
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
	BuildToolbar();
	BuildBotList();
	BuildCenter();
	BuildCard();
}

void SWB_AIInspectorPanel::BuildToolbar()
{
	ToolbarBox->ClearChildren();
	const float Step = Value(&UWB_AIDebugStyleProfile::SpacingStep);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	const UWB_AIDebugStyleProfile* Configured = GetDefault<UWB_ToolsDeveloperSettings>()->AIDebugStyle.Get();

	TSharedRef<SWrapBox> Bar = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(Step * 3.f, Step * 2.f));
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
			SNew(STextBlock).Text(Txt(Debug ? UWB_AIInspectorLibrary::GetSessionText() : FString(TEXT("No PIE"))))
			.Font(Font(true, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		]
	];
	if (!Configured)
	{
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("NoStyle", "AI Debug Style not set (Project Settings > WB Tools): default charter"))
			.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::Cut))
		];
	}
	// Lot 4: pause, step and the overrides counter act; lot 3: cameras; lot 5: 3D layers.
	Bar->AddSlot().VAlign(VAlign_Center)[MakeButton(TEXT("Pause AI"), false, FOnClicked())];
	Bar->AddSlot().VAlign(VAlign_Center)[MakeButton(TEXT("Step"), false, FOnClicked())];
	const int32 Overrides = Debug ? Debug->GetGateOverrides().Num() : 0;
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(STextBlock).Text(Txt(FString::Printf(TEXT("%d override%s"), Overrides, Overrides == 1 ? TEXT("") : TEXT("s"))))
		.Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize), TEXT("SemiBold")))
		.ColorAndOpacity(Overrides > 0 ? Color(&UWB_AIDebugStyleProfile::Cut) : Color(&UWB_AIDebugStyleProfile::TextSecondary))
	];
	TSharedRef<SHorizontalBox> Cameras = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("Camera", "Camera")).Font(Font(false, Value(&UWB_AIDebugStyleProfile::SmallSize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
	for (const TCHAR* Mode : { TEXT("Ball"), TEXT("P1"), TEXT("Selected bot"), TEXT("God View") })
	{
		Cameras->AddSlot().AutoWidth()[MakeButton(Mode, false, FOnClicked())];
	}
	Bar->AddSlot().VAlign(VAlign_Center)[Cameras];
	Bar->AddSlot().VAlign(VAlign_Center)[MakeButton(TEXT("3D layers"), false, FOnClicked())];
	TSharedRef<SHorizontalBox> Pages = SNew(SHorizontalBox);
	const TArray<TPair<EWB_AIInspectorPage, FString>> PageList = {
		{ EWB_AIInspectorPage::Ladder, TEXT("Ladder") }, { EWB_AIInspectorPage::Switches, TEXT("Switches") }, { EWB_AIInspectorPage::Tests, TEXT("Tests") } };
	for (const TPair<EWB_AIInspectorPage, FString>& Entry : PageList)
	{
		Pages->AddSlot().AutoWidth()[MakeButton(Entry.Value, true, FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnSelectPage, Entry.Key), Page == Entry.Key)];
	}
	Bar->AddSlot().VAlign(VAlign_Center)[Pages];

	ToolbarBox->AddSlot().AutoHeight()
	[
		SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_AIDebugStyleProfile::Surface), 0.f))
		.Padding(Step * 5.f, Step * 3.f)
		[
			Bar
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

	const TArray<AController*> AllBots = Debug->GetFieldBots(-1);
	if (!SelectedBot.IsValid() && AllBots.Num() > 0)
	{
		SelectedBot = AllBots[0];
	}
	const TArray<FWB_AIInspectorGoalkeeper> Goalkeepers = UWB_AIInspectorLibrary::GetGoalkeepers();

	for (int32 Team = 0; Team < 2; ++Team)
	{
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		auto AddRow = [&](const FString& Name, const FString& Summary, bool bSelected, bool bSelectable, TWeakObjectPtr<AController> Bot)
		{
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
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step, 0.f)[MakeButton(TEXT("S"), false, FOnClicked())]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)[MakeButton(TEXT("M"), false, FOnClicked())]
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
			if (Debug->IsBotPaused(Bot))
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
		SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("MixingLater", "Solo / Mute: lot 4. Goalkeepers are out of the field AI, read only."))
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
	if (Page != EWB_AIInspectorPage::Ladder)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, Step * 10.f)
		[
			SNew(STextBlock).Justification(ETextJustify::Center)
			.Text(Page == EWB_AIInspectorPage::Switches ? LOCTEXT("SwitchesLater", "Switches and coordinator locks: lot 4 of the AI debug tools (WB.AI.Gate meanwhile).")
				: LOCTEXT("TestsLater", "Provoke situations, seed, presets: lot 6 of the AI debug tools (WB.AI.Seed meanwhile)."))
			.Font(Font(false, Value(&UWB_AIDebugStyleProfile::BodySize))).ColorAndOpacity(Color(&UWB_AIDebugStyleProfile::TextSecondary))
		];
		return;
	}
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
	TSharedRef<SWrapBox> Legend = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(Step * 3.f, Step));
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
			{ TEXT("Paused"), Card.bPaused ? TEXT("yes") : TEXT("no") } })
	];

	// Measures of lot 3: last value of each, "not computed" for the ones the bot did not need yet.
	const TArray<FGameplayTag> MeasureTags = {
		WBAITags::MeasureEnemyGoalCoverage(), WBAITags::MeasureOwnGoalCoverage(), WBAITags::MeasureBlockedShotLines(), WBAITags::MeasureWallAheadRatio(),
		WBAITags::MeasureCarrierPressure(), WBAITags::MeasurePassTarget(), WBAITags::MeasureNearestEnemyDist(), WBAITags::MeasureTargetDist(),
		WBAITags::MeasureGoalDist(), WBAITags::MeasureCarrierToOwnGoalDist(), WBAITags::MeasurePathVsWall() };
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

// ---- Actions ----

FReply SWB_AIInspectorPanel::OnSelectBot(TWeakObjectPtr<AController> Bot)
{
	SelectedBot = Bot;
	bDirty = true;
	return FReply::Handled();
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

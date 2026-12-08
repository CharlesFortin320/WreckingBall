// Fill out your copyright notice in the Description page of Project Settings.

// AI Inspector, Tests page: provoked situations, seed of the draws, presets.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/AIInspector/SWB_AIInspectorPanelShared.h"

#define LOCTEXT_NAMESPACE "WBAIInspector"

void SWB_AIInspectorPanel::BuildTestsPage(UWB_AIDebugSubsystem* Debug)
{
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
	AController* Bot = SelectedBot.Get();
	TWeakObjectPtr<AController> WeakBot = Bot;

	auto CardWithHeader = [&](TSharedRef<SWidget> HeaderWidget, TSharedRef<SWidget> Body)
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
		[
			FWB_ToolsStyle::Get().MakeCard(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[HeaderWidget]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Border), 0.f))]]
				+ SVerticalBox::Slot().AutoHeight().Padding(Step * 3.f, Step * 2.f)[Body])
		];
	};
	auto Card = [&](const FString& Title, TSharedRef<SWidget> Body)
	{
		CardWithHeader(SNew(STextBlock).Text(Txt(Title)).Font(Font(false, Value(&UWB_ToolsStyleProfile::BodySize), TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary)), Body);
	};

	if (!LastMessage.IsEmpty())
	{
		CenterBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
		[
			SNew(STextBlock).AutoWrapText(true).Text(Txt(LastMessage)).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::Link))
		];
	}

	// Provoked situations: the same path as the real event.
	TSharedRef<SWrapBox> Events = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(CenterBox, Value(&UWB_ToolsStyleProfile::SpacingStep) * 6.f); }).InnerSlotPadding(FVector2D(Step * 2.f, Step * 2.f));
	const TArray<EWB_AIDebugEvent> BotEvents = { EWB_AIDebugEvent::GiveBall, EWB_AIDebugEvent::PassToBot, EWB_AIDebugEvent::Stun, EWB_AIDebugEvent::EnergyEmpty,
		EWB_AIDebugEvent::EnergyFull, EWB_AIDebugEvent::WallUnbreakable, EWB_AIDebugEvent::Go };
	for (const EWB_AIDebugEvent Event : BotEvents)
	{
		const bool bNeedsBot = Event != EWB_AIDebugEvent::Go;
		Events->AddSlot()
		[
			FWB_ToolsStyle::Get().MakeButton(Txt(UEnum::GetDisplayValueAsText(Event).ToString()), !bNeedsBot || Bot != nullptr, FOnClicked::CreateLambda([this, Event, WeakBot]()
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
		FWB_ToolsStyle::Get().MakeButton(Txt(bArmed ? TEXT("Free ball: click in the God View...") : TEXT("Free ball at a point")), true, Act([](UWB_AIDebugSubsystem& D)
		{
			if (D.GetDebugCamera() != EWB_AIDebugCamera::GodView)
			{
				D.SetDebugCamera(EWB_AIDebugCamera::GodView);
			}
			D.ArmFreeBallClick();
		}), bArmed)
	];
	// Header: the selected bot and the holder of the ball (the same player twice when the selected bot holds it), each with its team swatch.
	const float Body = Value(&UWB_ToolsStyleProfile::BodySize);
	auto Swatch = [this, Step](TAttribute<FLinearColor> TeamFill, TAttribute<EVisibility> Shown)
	{
		return SNew(SBox).WidthOverride(Step * 2.5f).HeightOverride(Step * 2.5f).Visibility(Shown)
			[
				SNew(SBorder).BorderImage_Lambda([this, TeamFill]() { return Rounded(TeamFill.Get(), Value(&UWB_ToolsStyleProfile::RingWidth)); })
			];
	};
	auto HeaderRow = [&](const FString& Title, TSharedRef<SWidget> SwatchWidget, TAttribute<FText> Name)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(Txt(Title)).Font(Font(false, Body, TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)[SwatchWidget]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Name).Font(Font(false, Body, TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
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
		SNew(STextBlock).Text(LOCTEXT("BallHolder", "Ball holder")).Font(Font(false, Body, TEXT("SemiBold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary)),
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
			FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Apply")), true, FOnClicked::CreateLambda([this]()
			{
				LastMessage = ReportAction(UWB_AIInspectorLibrary::SetSeed(SeedValue));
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
				FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Save current as preset")), true, FOnClicked::CreateLambda([this]()
				{
					LastMessage = ReportAction(UWB_AIInspectorLibrary::SavePreset(PresetName));
					bDirty = true;
					return FReply::Handled();
				}))
			]
		];
	const TArray<FString> Names = UWB_AIInspectorLibrary::GetPresetNames();
	if (Names.IsEmpty())
	{
		Presets->AddSlot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("NoPreset", "No preset in the preset folder yet.")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))];
	}
	for (const FString& Name : Names)
	{
		Presets->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Txt(Name)).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Apply preset")), true, FOnClicked::CreateLambda([this, Name]()
				{
					LastMessage = ReportAction(UWB_AIInspectorLibrary::ApplyPreset(Name));
					bDirty = true;
					return FReply::Handled();
				}))
			]
		];
	}
	Presets->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)
	[
		SNew(STextBlock).AutoWrapText(true).Text(LOCTEXT("PresetGym", "A gym applies a preset when it starts: bApplyAIDebugPreset and AIDebugPreset on its DA_Gym_* (off by default)."))
		.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
	];
	Card(TEXT("Presets"), Presets);
}

#undef LOCTEXT_NAMESPACE

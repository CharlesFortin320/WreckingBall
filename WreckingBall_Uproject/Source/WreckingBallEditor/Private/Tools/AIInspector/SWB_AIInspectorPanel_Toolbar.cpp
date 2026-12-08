// Fill out your copyright notice in the Description page of Project Settings.

// AI Inspector, Toolbar: Play / Stop, pause and step, overrides, cameras, labels, 3D layers, overhead texts, pages.

#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/AIInspector/SWB_AIInspectorPanelShared.h"

#define LOCTEXT_NAMESPACE "WBAIInspector"

void SWB_AIInspectorPanel::BuildToolbar()
{
	ToolbarBox->ClearChildren();
	const float Step = Value(&UWB_ToolsStyleProfile::SpacingStep);
	const float Small = Value(&UWB_ToolsStyleProfile::SmallSize);
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	const bool bStyleMissing = FWB_ToolsStyle::Get().IsProfileMissing();
	const bool bInPIE = GEditor && GEditor->PlayWorld != nullptr;

	TSharedRef<SWrapBox> Bar = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(ToolbarBox, Value(&UWB_ToolsStyleProfile::SpacingStep) * 10.f); }).InnerSlotPadding(FVector2D(Step * 3.f, Step * 2.f));
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(STextBlock).Text(LOCTEXT("Title", "WB Tools > Debug > AI Inspector"))
		.Font(Font(false, Value(&UWB_ToolsStyleProfile::TitleSize), TEXT("Bold"))).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
	];
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		SNew(SBox)
		.MinDesiredHeight(Value(&UWB_ToolsStyleProfile::MinClickHeight))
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
		.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_ToolsStyleProfile::ControlRadius), Color(&UWB_ToolsStyleProfile::Border), 1.f))
		.Padding(Step * 2.f, Step)
		[
			// The clock moves at each frame without rebuilding the toolbar.
			SNew(STextBlock)
			.Text_Lambda([]()
			{
				const UWB_AIDebugSubsystem* PIEDebug = UWB_AIInspectorLibrary::GetPIEDebug();
				return Txt(PIEDebug ? FString::Printf(TEXT("%s | seed %d"), *UWB_AIInspectorLibrary::GetSessionText(), PIEDebug->GetSeed()) : FString(TEXT("No PIE")));
			})
			.Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
			.BorderImage(Rounded(FLinearColor::Transparent, Value(&UWB_ToolsStyleProfile::ControlRadius), Color(&UWB_ToolsStyleProfile::Border), 1.f))
			.Padding(Step * 2.f, Step * 0.5f)
			.ToolTipText(LOCTEXT("GameSpeedTip", "Game speed of the match (1 = normal, 0.5 = half speed). Same as the console command WB.Debug.GameSpeed. Each Play starts at Editor Preferences > WB Tools > Default Game Speed; limits in Project Settings > Game > WB Debug."))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
				[
					SNew(STextBlock).Text(LOCTEXT("GameSpeed", "Game speed")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
					.Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Reset")), bInPIE, FOnClicked::CreateLambda([DefaultSpeed]()
					{
						if (UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld())
						{
							UWB_GameSpeedLibrary::SetGameSpeed(World, DefaultSpeed);
						}
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(), Txt(FString::Printf(TEXT("Back to your default speed: x%.2f (Editor Preferences > WB Tools)."), DefaultSpeed)))
				]
			]
		];
	}

	if (bStyleMissing)
	{
		Bar->AddSlot().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("NoStyle", "WB Tools Style not set (Project Settings > WB Tools > Style): default charter"))
			.Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::Cut))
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
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(bAllPaused ? TEXT("Resume AI") : TEXT("Pause AI")), AllBots.Num() > 0,
				Act([bAllPaused](UWB_AIDebugSubsystem& D) { D.SetAllBotsPaused(!bAllPaused); }), bAllPaused)]
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(bBotPaused ? TEXT("Resume bot") : TEXT("Pause bot")), Bot != nullptr,
				Act([WeakBot, bBotPaused](UWB_AIDebugSubsystem& D) { D.SetBotPaused(WeakBot.Get(), !bBotPaused); }), bBotPaused)]
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Step")), bBotPaused, Act([WeakBot](UWB_AIDebugSubsystem& D) { D.StepBot(WeakBot.Get()); }))]
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Step all")), bAnyPaused, Act([](UWB_AIDebugSubsystem& D)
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
			FWB_ToolsStyle::Get().MakeButton(Txt(FString::Printf(TEXT("%d override%s"), Active.Num(), Active.Num() == 1 ? TEXT("") : TEXT("s"))), true,
				FOnClicked::CreateLambda([this]() { bShowOverrides = !bShowOverrides; bDirty = true; return FReply::Handled(); }), bShowOverrides,
				Active.Num() > 0 ? TOptional<FLinearColor>(Color(&UWB_ToolsStyleProfile::Cut)) : TOptional<FLinearColor>())
		];

		// Cameras: a player camera only for a human who plays.
		TSharedRef<SHorizontalBox> Cameras = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("Camera", "Camera")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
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
			Cameras->AddSlot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(Entry.Value), true, Act([Camera](UWB_AIDebugSubsystem& D) { D.SetDebugCamera(Camera); }), Debug->GetDebugCamera() == Camera)];
		}
		if (Debug->GetDebugCamera() == EWB_AIDebugCamera::GodView)
		{
			const bool bOrtho = Debug->IsGodViewOrthographic();
			Cameras->AddSlot().AutoWidth().Padding(Step * 2.f, 0.f, 0.f, 0.f)[FWB_ToolsStyle::Get().MakeButton(Txt(bOrtho ? TEXT("Orthographic") : TEXT("Perspective")), true,
				Act([bOrtho](UWB_AIDebugSubsystem& D) { D.SetGodViewOrthographic(!bOrtho); }))];
			Cameras->AddSlot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Reset framing")), true, Act([](UWB_AIDebugSubsystem& D) { D.ResetGodViewFraming(); }))];
		}
		Bar->AddSlot().VAlign(VAlign_Center)[Cameras];

		// World labels.
		TSharedRef<SHorizontalBox> Labels = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("Labels", "Labels")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
			];
		const TArray<TPair<EWB_AILabelMode, FString>> LabelList = {
			{ EWB_AILabelMode::Off, TEXT("Off") }, { EWB_AILabelMode::Focus, TEXT("Focus") }, { EWB_AILabelMode::All, TEXT("All") } };
		for (const TPair<EWB_AILabelMode, FString>& Entry : LabelList)
		{
			const EWB_AILabelMode Mode = Entry.Key;
			Labels->AddSlot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(Entry.Value), true, Act([Mode](UWB_AIDebugSubsystem& D) { D.SetLabelMode(Mode); }), Debug->GetLabelMode() == Mode)];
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
			FWB_ToolsStyle::Get().MakeButton(Txt(FString::Printf(TEXT("3D layers (%d)"), LayersOn)), true,
				FOnClicked::CreateLambda([this]() { bShowLayers = !bShowLayers; bDirty = true; return FReply::Handled(); }), bShowLayers)
		];
	}

	// Texts above the characters: a personal setting, available outside PIE too (applied at the next Play).
	const FGameplayTagContainer& HiddenChannels = GetDefault<UWB_ToolsUserSettings>()->HiddenOverheadChannels;
	Bar->AddSlot().VAlign(VAlign_Center)
	[
		FWB_ToolsStyle::Get().MakeButton(Txt(HiddenChannels.IsEmpty() ? FString(TEXT("Overhead")) : FString::Printf(TEXT("Overhead (%d hidden)"), HiddenChannels.Num())), true,
			FOnClicked::CreateLambda([this]() { bShowOverhead = !bShowOverhead; bDirty = true; return FReply::Handled(); }), bShowOverhead,
			TOptional<FLinearColor>(), Txt(TEXT("Debug texts above the characters, by channel: hide the ones you do not need (kept in Editor Preferences).")))
	];

	TSharedRef<SHorizontalBox> Pages = SNew(SHorizontalBox);
	const TArray<TPair<EWB_AIInspectorPage, FString>> PageList = {
		{ EWB_AIInspectorPage::Ladder, TEXT("Ladder") }, { EWB_AIInspectorPage::Switches, TEXT("Switches") }, { EWB_AIInspectorPage::Tests, TEXT("Tests") } };
	for (const TPair<EWB_AIInspectorPage, FString>& Entry : PageList)
	{
		Pages->AddSlot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(Entry.Value), true, FOnClicked::CreateSP(this, &SWB_AIInspectorPanel::OnSelectPage, Entry.Key), Page == Entry.Key)];
	}
	Bar->AddSlot().VAlign(VAlign_Center)[Pages];

	TSharedRef<SVerticalBox> Content = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Bar];

	// Overrides list: one line each, and Reset all to Auto.
	if (Debug && bShowOverrides)
	{
		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		if (Active.IsEmpty())
		{
			List->AddSlot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("NoOverride", "Every switch on Auto, no Solo, no Mute, no pause.")).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))];
		}
		for (const FString& Line : Active)
		{
			List->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)[SNew(STextBlock).Text(Txt(Line)).Font(Font(true, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::Cut))];
		}
		Content->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[List]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Reset all to Auto")), Active.Num() > 0, Act([](UWB_AIDebugSubsystem& D) { D.ResetAllDebugSettings(); }))]
		];
	}

	// 3D layers: each one alone, for the selected bot or every bot.
	if (Debug && bShowLayers)
	{
		TSharedRef<SWrapBox> Layers = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(ToolbarBox, Value(&UWB_ToolsStyleProfile::SpacingStep) * 10.f); }).InnerSlotPadding(FVector2D(Step * 3.f, Step));
		const bool bAll = Debug->AreLayersForAllBots();
		Layers->AddSlot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Selected bot")), true, Act([](UWB_AIDebugSubsystem& D) { D.SetLayersForAllBots(false); }), !bAll)]
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("All bots")), true, Act([](UWB_AIDebugSubsystem& D) { D.SetLayersForAllBots(true); }), bAll)]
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
					SNew(STextBlock).Text(UEnum::GetDisplayValueAsText(Layer)).Font(Font(false, Small)).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextPrimary))
				]
			];
		}
		Content->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)[Layers];
	}

	// Overhead channels: shown / hidden, and whether something draws on the channel now.
	if (bShowOverhead)
	{
		TSharedRef<SWrapBox> Channels = SNew(SWrapBox).UseAllottedSize(false).PreferredSize_Lambda([this]() { return WrapWidth(ToolbarBox, Value(&UWB_ToolsStyleProfile::SpacingStep) * 10.f); }).InnerSlotPadding(FVector2D(Step * 3.f, Step));
		const UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
		Channels->AddSlot()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Show all")), !HiddenChannels.IsEmpty(), FOnClicked::CreateLambda([this]()
				{
					UWB_AIInspectorLibrary::SetOverheadChannel(TEXT("all"), false);
					bDirty = true;
					return FReply::Handled();
				}))]
			+ SHorizontalBox::Slot().AutoWidth()[FWB_ToolsStyle::Get().MakeButton(Txt(TEXT("Hide all")), true, FOnClicked::CreateLambda([this]()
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
					.ColorAndOpacity(bDrawn || !World ? Color(&UWB_ToolsStyleProfile::TextPrimary) : Color(&UWB_ToolsStyleProfile::TextDim))
				]
			];
		}
		Content->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)[Channels];
	}

	ToolbarBox->AddSlot().AutoHeight()
	[
		SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Surface), 0.f))
		.Padding(Step * 5.f, Step * 3.f)
		[
			Content
		]
	];
	ToolbarBox->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(1.f)[SNew(SBorder).BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Border), 0.f))]];
}

#undef LOCTEXT_NAMESPACE

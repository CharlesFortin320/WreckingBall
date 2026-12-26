#include "UI/Loading/WB_LoadingScreenSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Hub/Launch/WB_LaunchRulesData.h"
#include "Hub/Launch/WB_MapInfo.h"
#include "Match/WB_TeamLibrary.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Misc/PackageName.h"
#include "Components/PrimitiveComponent.h"
#include "ShaderPipelineCache.h"
#include "UObject/UObjectIterator.h"
#include "Session/WB_GameState_Base.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionRulesData.h"
#include "Session/WB_SessionTags.h"
#include "UI/Loading/WB_LoadingScreenData.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBLoading, Log, All);

namespace
{
	/** Above every other viewport widget (CommonUI layers, debug HUD). Technical value, no gameplay effect. */
	constexpr int32 LoadingScreenZOrder = 10000;

	/** Teams shown by the loading screen. */
	constexpr int32 NumLoadingTeams = 2;

	/** Image readiness: frames the new map must have drawn before its PSO count is trusted (the first frames still issue requests). Technical value. */
	constexpr int32 MinRenderedFrames = 3;

	/** Image readiness: frames in a row without any PSO precompile left before the image is called complete. Technical value. */
	constexpr int32 QuietFramesForReady = 5;

	/** Bots fill each team up to TeamSize cards, as in the match (HM-29). Counts: humans already in each team. */
	void AddBotCards(FWB_LoadingRoster& Roster, const int32 (&Counts)[NumLoadingTeams], int32 TeamSize, const UWB_LoadingScreenData& Data)
	{
		for (int32 TeamIndex = 0; TeamIndex < NumLoadingTeams; ++TeamIndex)
		{
			for (int32 Count = Counts[TeamIndex]; Count < TeamSize; ++Count)
			{
				FWB_LoadingPlayerEntry& Bot = Roster.Players.AddDefaulted_GetRef();
				Bot.DisplayName = Data.BotDisplayName;
				Bot.TeamIndex = TeamIndex;
				Bot.Color = Roster.Teams.IsValidIndex(TeamIndex) ? Roster.Teams[TeamIndex].Definition.IndicatorColor : FLinearColor::White;
				Bot.Label = Data.BotLabel;
				Bot.bIsBot = true;
				Bot.LoadState = WBTags::Loading_State_Ready;
			}
		}
	}

	UWB_LoadingScreenSubsystem* GetSubsystemFromWorld(const UWorld* World)
	{
		UWB_LoadingScreenSubsystem* Subsystem = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(World);
		if (!Subsystem)
		{
			UE_LOG(LogWBLoading, Warning, TEXT("No game world: run the command in Play."));
		}
		return Subsystem;
	}

	FAutoConsoleCommandWithWorld GLoadingShowCommand(
		TEXT("WB.Loading.Show"),
		TEXT("WB.Loading.Show: shows the loading screen with its current roster."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UWB_LoadingScreenSubsystem* Subsystem = GetSubsystemFromWorld(World))
			{
				Subsystem->ShowLoadingScreen();
			}
		}));

	FAutoConsoleCommandWithWorld GLoadingHideCommand(
		TEXT("WB.Loading.Hide"),
		TEXT("WB.Loading.Hide: hides the loading screen (after MinDisplayTime, then fade out)."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UWB_LoadingScreenSubsystem* Subsystem = GetSubsystemFromWorld(World))
			{
				Subsystem->HideLoadingScreen();
			}
		}));

	FAutoConsoleCommandWithWorld GLoadingRetryCommand(
		TEXT("WB.Loading.Retry"),
		TEXT("WB.Loading.Retry: a stalled loading of this machine waits again for its first complete image (ImageReadyMaxWaitTime)."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UWB_LoadingScreenSubsystem* Subsystem = GetSubsystemFromWorld(World))
			{
				Subsystem->RetryStalledLoading();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GLoadingFakeCommand(
		TEXT("WB.Loading.Fake"),
		TEXT("WB.Loading.Fake <NumHumans> <NumLocal>: shows the loading screen with a fake roster (every card state used). Example: WB.Loading.Fake 5 2."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const int32 NumHumans = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 2;
			const int32 NumLocal = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1;
			if (UWB_LoadingScreenSubsystem* Subsystem = GetSubsystemFromWorld(World))
			{
				Subsystem->ShowFakeRoster(NumHumans, NumLocal);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GLoadingSessionCommand(
		TEXT("WB.Loading.Session"),
		TEXT("WB.Loading.Session <Map>: shows the loading screen with the roster of the current session (humans with a team, bots) for the map <Map> (name or /Game path), whose load percentage is read during the travel. Test of the network states before the travel."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_LoadingScreenSubsystem* Subsystem = GetSubsystemFromWorld(World);
			if (!Subsystem)
			{
				return;
			}
			const AWB_GameState_Base* SessionState = World->GetGameState<AWB_GameState_Base>();
			FWB_LoadingRoster NewRoster = Subsystem->BuildRosterFromSession(nullptr, SessionState ? SessionState->GetTeamColors() : TArray<int32>());
			if (Args.Num() > 0)
			{
				FString LongName = Args[0];
				if (!LongName.StartsWith(TEXT("/")))
				{
					FPackageName::SearchForPackageOnDisk(Args[0] + FPackageName::GetMapPackageExtension(), &LongName);
				}
				NewRoster.MapPackageName = FName(*LongName);
				NewRoster.MapDisplayName = FText::FromString(FPackageName::GetShortName(LongName));
			}
			Subsystem->SetRoster(NewRoster);
			Subsystem->ShowLoadingScreen();
		}));

	FAutoConsoleCommandWithWorldAndArgs GLoadingSetStateCommand(
		TEXT("WB.Loading.SetState"),
		TEXT("WB.Loading.SetState <PlayerId> <Ready|Loading|Connecting|Dropped> [Percent]: changes the state of one card of the loading screen. Example: WB.Loading.SetState 101 Ready."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (Args.Num() < 2)
			{
				UE_LOG(LogWBLoading, Warning, TEXT("WB.Loading.SetState <PlayerId> <Ready|Loading|Connecting|Dropped> [Percent]"));
				return;
			}
			const FGameplayTag State = FGameplayTag::RequestGameplayTag(FName(*(TEXT("Loading.State.") + Args[1])), false);
			if (!State.IsValid())
			{
				UE_LOG(LogWBLoading, Warning, TEXT("WB.Loading.SetState: unknown state %s."), *Args[1]);
				return;
			}
			const int32 PlayerId = FCString::Atoi(*Args[0]);
			const int32 Percent = Args.Num() > 2 ? FCString::Atoi(*Args[2]) : -1;
			if (UWB_LoadingScreenSubsystem* Subsystem = GetSubsystemFromWorld(World))
			{
				if (!Subsystem->SetPlayerLoadState(PlayerId, State, Percent))
				{
					UE_LOG(LogWBLoading, Warning, TEXT("WB.Loading.SetState: no card with PlayerId %d."), PlayerId);
				}
			}
		}));
}

// ---- Subsystem ----

void UWB_LoadingScreenSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(FadeHandle);
	FTSTicker::GetCoreTicker().RemoveTicker(HideDelayHandle);
	FTSTicker::GetCoreTicker().RemoveTicker(TravelHideHandle);
	FadeHandle.Reset();
	HideDelayHandle.Reset();
	TravelHideHandle.Reset();
	if (ViewportContent.IsValid())
	{
		if (UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient())
		{
			Viewport->RemoveViewportWidgetContent(ViewportContent.ToSharedRef());
		}
	}
	ViewportContent.Reset();
	LoadingWidget = nullptr;
	KindWidgets.Reset();
	Super::Deinitialize();
}

UWB_LoadingScreenSubsystem* UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UWB_LoadingScreenSubsystem>() : nullptr;
}

void UWB_LoadingScreenSubsystem::ShowLoadingScreen(EWB_LoadingScreenKind Kind)
{
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	if (!Data)
	{
		return;
	}
	if (bShown && !bHiding && ShownKind == Kind)
	{
		return;
	}
	if (bShown && ShownKind != Kind)
	{
		// Another kind shows: it leaves at once, the new one fades in.
		FTSTicker::GetCoreTicker().RemoveTicker(FadeHandle);
		FadeHandle.Reset();
		if (ViewportContent.IsValid())
		{
			if (UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient())
			{
				Viewport->RemoveViewportWidgetContent(ViewportContent.ToSharedRef());
			}
		}
		bShown = false;
		bHiding = false;
	}
	if (!EnsureWidget(Data, Kind))
	{
		return;
	}
	ShownKind = Kind;
	FTSTicker::GetCoreTicker().RemoveTicker(HideDelayHandle);
	HideDelayHandle.Reset();
	const bool bWasFadingOut = bHiding;
	bHiding = false;
	bShown = true;
	ShownTime = FPlatformTime::Seconds();

	if (!bWasFadingOut)
	{
		if (UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient())
		{
			Viewport->AddViewportWidgetContent(ViewportContent.ToSharedRef(), LoadingScreenZOrder);
		}
		LoadingWidget->SetRenderOpacity(0.f);
	}
	LoadingWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	SetLocalPlayersBlocked(true);
	StartFade(1.f, Data->FadeInDuration);
	UE_LOG(LogWBLoading, Log, TEXT("Loading screen shown (%d cards)."), Roster.Players.Num());
	OnLoadingScreenShown.Broadcast();
}

void UWB_LoadingScreenSubsystem::HideLoadingScreen()
{
	if (!bShown || bHiding)
	{
		return;
	}
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	bHiding = true;
	const double Remaining = (Data ? Data->MinDisplayTime : 0.f) - (FPlatformTime::Seconds() - ShownTime);
	if (Remaining <= 0.0)
	{
		BeginFadeOut();
		return;
	}
	HideDelayHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
	{
		HideDelayHandle.Reset();
		BeginFadeOut();
		return false;
	}), static_cast<float>(Remaining));
}

void UWB_LoadingScreenSubsystem::BeginFadeOut()
{
	if (!bHiding)
	{
		return;
	}
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	StartFade(0.f, Data ? Data->FadeOutDuration : 0.f);
}

void UWB_LoadingScreenSubsystem::FinishHide()
{
	bShown = false;
	bHiding = false;
	if (ViewportContent.IsValid())
	{
		if (UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient())
		{
			Viewport->RemoveViewportWidgetContent(ViewportContent.ToSharedRef());
		}
	}
	SetLocalPlayersBlocked(false);
	TravelStartWorld.Reset();
	UE_LOG(LogWBLoading, Log, TEXT("Loading screen hidden."));
	OnLoadingScreenHidden.Broadcast();
}

bool UWB_LoadingScreenSubsystem::EnsureWidget(const UWB_LoadingScreenData* Data, EWB_LoadingScreenKind Kind)
{
	UUserWidget* Widget = KindWidgets.FindRef(Kind);
	if (!Widget)
	{
		const bool bReturn = Kind == EWB_LoadingScreenKind::ReturnToHub;
		UClass* WidgetClass = (bReturn ? Data->ReturnToHubWidgetClass : Data->LoadingWidgetClass).LoadSynchronous();
		if (!WidgetClass)
		{
			UE_LOG(LogWBLoading, Warning, TEXT("DA_LoadingScreen_Default has no %s: no loading screen."), bReturn ? TEXT("ReturnToHubWidgetClass") : TEXT("LoadingWidgetClass"));
			return false;
		}
		// Owned by the game instance, not a player or a world: it survives the seamless travel.
		Widget = CreateWidget<UUserWidget>(GetGameInstance(), WidgetClass);
		if (!Widget)
		{
			UE_LOG(LogWBLoading, Warning, TEXT("Could not create the loading widget %s."), *GetNameSafe(WidgetClass));
			return false;
		}
		KindWidgets.Add(Kind, Widget);
	}
	LoadingWidget = Widget;
	ViewportContent = Widget->TakeWidget();
	return true;
}

// ---- Session travel (A5b) ----

void UWB_LoadingScreenSubsystem::ShowForSessionTravel(FName MapPackage, const TArray<int32>& TeamColors, EWB_LoadingScreenKind Kind)
{
	const UWB_MapInfo* MapInfo = nullptr;
	if (const UWB_LaunchRulesData* LaunchRules = UWB_LaunchRulesData::GetLaunchRules())
	{
		for (const UWB_MapInfo* Candidate : LaunchRules->Maps)
		{
			if (Candidate && FName(*Candidate->Level.GetLongPackageName()) == MapPackage)
			{
				MapInfo = Candidate;
				break;
			}
		}
	}
	FWB_LoadingRoster NewRoster = BuildRosterFromSession(MapInfo, TeamColors, false);
	if (NewRoster.MapPackageName.IsNone())
	{
		NewRoster.MapPackageName = MapPackage;
		NewRoster.MapDisplayName = FText::FromString(FPackageName::GetShortName(MapPackage));
	}
	SetRoster(NewRoster);

	// A new trip: the readiness of the map left behind no longer counts.
	TravelStartWorld = GetGameInstance()->GetWorld();
	ReadinessWorld.Reset();
	ImageReadiness = EWB_ImageReadiness::Waiting;

	ShowLoadingScreen(Kind);
	if (bShown && !TravelHideHandle.IsValid())
	{
		TravelHideHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UWB_LoadingScreenSubsystem::TickTravelHide));
	}
	UE_LOG(LogWBLoading, Log, TEXT("Session travel to %s: loading screen %s."), *MapPackage.ToString(), bShown ? TEXT("shown") : TEXT("refused"));
}

bool UWB_LoadingScreenSubsystem::TickTravelHide(float DeltaTime)
{
	if (!bShown || bHiding)
	{
		TravelHideHandle.Reset();
		return false;
	}
	UWorld* World = GetGameInstance()->GetWorld();
	const AWB_GameState_Base* SessionState = World ? World->GetGameState<AWB_GameState_Base>() : nullptr;
	// The new map, with its first complete image, and the server's word that every player is there.
	if (!SessionState || UpdateImageReadiness(World) != EWB_ImageReadiness::Ready || !SessionState->AreAllPlayersLoaded())
	{
		return true;
	}
	TravelHideHandle.Reset();
	HideLoadingScreen();
	return false;
}

namespace
{
	/** True while Primitive still compiles its PSOs (then boosted to the highest priority). Components whose precache never ran are skipped:
	 * the engine ensures against boosting them. */
	bool IsPrimitiveWaitingForPSOs(UPrimitiveComponent& Primitive)
	{
		return Primitive.GetPSOPrecacheComponentData().IsPSOPrecacheCalled() && Primitive.IsPSOPrecaching()
			&& Primitive.CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);
	}
}

EWB_ImageReadiness UWB_LoadingScreenSubsystem::UpdateImageReadiness(UWorld* World)
{
	// The map left behind, the transition map, or a map that has not begun play: not the image to wait for.
	if (!World || World == TravelStartWorld.Get() || !World->HasBegunPlay() || World->IsInSeamlessTravel())
	{
		return EWB_ImageReadiness::Waiting;
	}
	if (ReadinessWorld.Get() != World)
	{
		ReadinessWorld = World;
		ImageReadiness = EWB_ImageReadiness::Waiting;
		ReadinessStartTime = FPlatformTime::Seconds();
		ReadinessLastFrame = 0;
		ReadinessFramesSeen = 0;
		ReadinessQuietFrames = 0;
		PendingPrimitives.Reset();
		bPrimitivesScanned = false;
		UE_LOG(LogWBLoading, Log, TEXT("Image check of %s started (%u PSO precompiles left in the whole project)."), *GetNameSafe(World), FShaderPipelineCache::NumPrecompilesRemaining());
	}
	// Once per frame, whatever the number of local players asking.
	if (ImageReadiness != EWB_ImageReadiness::Waiting || ReadinessLastFrame == GFrameCounter)
	{
		return ImageReadiness;
	}
	ReadinessLastFrame = GFrameCounter;
	++ReadinessFramesSeen;
	const double Elapsed = FPlatformTime::Seconds() - ReadinessStartTime;
	if (ReadinessFramesSeen >= MinRenderedFrames)
	{
		if (!bPrimitivesScanned)
		{
			bPrimitivesScanned = true;
			UE_LOG(LogWBLoading, Log, TEXT("Image check of %s: %d visible component(s) wait for their PSOs."), *GetNameSafe(World), ScanPendingPrimitives(World));
		}
		else
		{
			// Still compiling: kept, and kept at the highest priority.
			PendingPrimitives.RemoveAllSwap([](const TWeakObjectPtr<UPrimitiveComponent>& Primitive)
			{
				return !Primitive.IsValid() || !IsPrimitiveWaitingForPSOs(*Primitive);
			});
		}
		ReadinessQuietFrames = PendingPrimitives.IsEmpty() ? ReadinessQuietFrames + 1 : 0;
		// Before saying ready, a last full scan catches the components that came after the first one.
		if (ReadinessQuietFrames >= QuietFramesForReady && ScanPendingPrimitives(World) == 0)
		{
			ImageReadiness = EWB_ImageReadiness::Ready;
			UE_LOG(LogWBLoading, Log, TEXT("Image of %s ready after %.2f s (%d frames, %u PSO precompiles left in the whole project)."),
				*GetNameSafe(World), Elapsed, ReadinessFramesSeen, FShaderPipelineCache::NumPrecompilesRemaining());
			return ImageReadiness;
		}
		if (ReadinessQuietFrames >= QuietFramesForReady)
		{
			ReadinessQuietFrames = 0;
		}
	}
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	if (Data && Elapsed > Data->ImageReadyMaxWaitTime)
	{
		ImageReadiness = EWB_ImageReadiness::Stalled;
		UE_LOG(LogWBLoading, Warning, TEXT("Image of %s not ready after %.0f s (%d visible component(s) still wait for their PSOs): loading stalled."),
			*GetNameSafe(World), Elapsed, PendingPrimitives.Num());
		for (const TWeakObjectPtr<UPrimitiveComponent>& Primitive : PendingPrimitives)
		{
			UE_LOG(LogWBLoading, Log, TEXT("  still waiting: %s"), *GetPathNameSafe(Primitive.Get()));
		}
		OnLoadingStalled.Broadcast();
	}
	return ImageReadiness;
}

void UWB_LoadingScreenSubsystem::RetryStalledLoading()
{
	if (ImageReadiness != EWB_ImageReadiness::Stalled)
	{
		return;
	}
	ImageReadiness = EWB_ImageReadiness::Waiting;
	ReadinessStartTime = FPlatformTime::Seconds();
	ReadinessQuietFrames = 0;
	UE_LOG(LogWBLoading, Log, TEXT("Stalled loading: waiting again for the first complete image."));
}

int32 UWB_LoadingScreenSubsystem::ScanPendingPrimitives(const UWorld* World)
{
	PendingPrimitives.Reset();
	for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
	{
		UPrimitiveComponent* Primitive = *It;
		if (Primitive->GetWorld() == World && Primitive->IsRegistered() && Primitive->ShouldRender() && IsPrimitiveWaitingForPSOs(*Primitive))
		{
			PendingPrimitives.Add(Primitive);
		}
	}
	return PendingPrimitives.Num();
}

void UWB_LoadingScreenSubsystem::SetLocalPlayersBlocked(bool bBlocked) const
{
	UWB_LocalPlayersSubsystem* LocalPlayers = GetGameInstance()->GetSubsystem<UWB_LocalPlayersSubsystem>();
	if (!LocalPlayers)
	{
		return;
	}
	for (ULocalPlayer* LocalPlayer : GetGameInstance()->GetLocalPlayers())
	{
		if (bBlocked)
		{
			LocalPlayers->PushInputBlock(LocalPlayer, WBTags::Input_Block_Loading);
		}
		else
		{
			LocalPlayers->PopInputBlock(LocalPlayer, WBTags::Input_Block_Loading);
		}
	}
}

// ---- Fades (real time) ----

void UWB_LoadingScreenSubsystem::StartFade(float TargetOpacity, float Duration)
{
	FTSTicker::GetCoreTicker().RemoveTicker(FadeHandle);
	FadeHandle.Reset();
	FadeFrom = LoadingWidget ? LoadingWidget->GetRenderOpacity() : TargetOpacity;
	FadeTo = TargetOpacity;
	FadeDuration = Duration;
	FadeElapsed = 0.f;
	if (TickFade(0.f))
	{
		FadeHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UWB_LoadingScreenSubsystem::TickFade));
	}
}

bool UWB_LoadingScreenSubsystem::TickFade(float DeltaTime)
{
	FadeElapsed += DeltaTime;
	const float Alpha = FadeDuration > KINDA_SMALL_NUMBER ? FMath::Clamp(FadeElapsed / FadeDuration, 0.f, 1.f) : 1.f;
	if (LoadingWidget)
	{
		LoadingWidget->SetRenderOpacity(FMath::Lerp(FadeFrom, FadeTo, Alpha));
	}
	if (Alpha < 1.f)
	{
		return true;
	}
	FadeHandle.Reset();
	if (bHiding)
	{
		FinishHide();
	}
	return false;
}

// ---- Roster ----

void UWB_LoadingScreenSubsystem::SetRoster(const FWB_LoadingRoster& NewRoster)
{
	Roster = NewRoster;
	OnRosterChanged.Broadcast();
}

bool UWB_LoadingScreenSubsystem::SetPlayerLoadState(int32 PlayerId, const FGameplayTag& LoadState, int32 LoadPercent)
{
	FWB_LoadingPlayerEntry* Entry = Roster.Players.FindByPredicate([PlayerId](const FWB_LoadingPlayerEntry& Player)
	{
		return !Player.bIsBot && Player.PlayerId == PlayerId;
	});
	if (!Entry)
	{
		return false;
	}
	const int32 Percent = LoadPercent < 0 ? -1 : FMath::Min(LoadPercent, 100);
	if (Entry->LoadState == LoadState && Entry->LoadPercent == Percent)
	{
		return true;
	}
	Entry->LoadState = LoadState;
	Entry->LoadPercent = Percent;
	OnRosterChanged.Broadcast();
	return true;
}

TArray<FWB_LoadingPlayerEntry> UWB_LoadingScreenSubsystem::GetTeamCards(int32 TeamIndex) const
{
	TArray<FWB_LoadingPlayerEntry> Cards = Roster.Players.FilterByPredicate([TeamIndex](const FWB_LoadingPlayerEntry& Player)
	{
		return Player.TeamIndex == TeamIndex;
	});
	Cards.StableSort([](const FWB_LoadingPlayerEntry& A, const FWB_LoadingPlayerEntry& B)
	{
		if (A.bIsBot != B.bIsBot)
		{
			return !A.bIsBot;
		}
		return !A.bIsBot && A.PlayerId < B.PlayerId;
	});
	return Cards;
}

bool UWB_LoadingScreenSubsystem::GetTeam(int32 TeamIndex, FWB_LoadingTeamEntry& OutTeam) const
{
	const FWB_LoadingTeamEntry* Team = Roster.Teams.FindByPredicate([TeamIndex](const FWB_LoadingTeamEntry& Entry) { return Entry.TeamIndex == TeamIndex; });
	OutTeam = Team ? *Team : FWB_LoadingTeamEntry();
	return Team != nullptr;
}

FWB_LoadingRoster UWB_LoadingScreenSubsystem::BuildRosterFromSession(const UWB_MapInfo* MapInfo, const TArray<int32>& TeamColors, bool bLocalPlayersReady) const
{
	FWB_LoadingRoster NewRoster;
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	const UWorld* World = GetGameInstance()->GetWorld();
	if (!Data || !World)
	{
		return NewRoster;
	}
	if (MapInfo)
	{
		NewRoster.MapDisplayName = MapInfo->DisplayName;
		NewRoster.MapPackageName = FName(*MapInfo->Level.GetLongPackageName());
		NewRoster.PlanTexture = MapInfo->LoadingPlanTexture;
	}

	// Team looks: the launch colors when given, else the colors of the current world.
	const UWB_TeamDefinitionData* Definitions = UWB_TeamLibrary::GetTeamDefinitions();
	for (int32 TeamIndex = 0; TeamIndex < NumLoadingTeams; ++TeamIndex)
	{
		FWB_LoadingTeamEntry& Team = NewRoster.Teams.AddDefaulted_GetRef();
		Team.TeamIndex = TeamIndex;
		if (Definitions && TeamColors.Num() == NumLoadingTeams && Definitions->ChoosableTeams.IsValidIndex(TeamColors[TeamIndex]))
		{
			Team.Definition = Definitions->ChoosableTeams[TeamColors[TeamIndex]];
		}
		else
		{
			UWB_TeamLibrary::GetTeamDefinition(World, TeamIndex, Team.Definition);
		}
	}

	// Humans with a team, by PlayerId (R3).
	int32 Counts[NumLoadingTeams] = { 0, 0 };
	if (const AGameStateBase* GameState = World->GetGameState())
	{
		for (APlayerState* PlayerState : GameState->PlayerArray)
		{
			const AWB_PlayerState* Player = Cast<AWB_PlayerState>(PlayerState);
			if (!Player || Player->IsABot() || !Player->HasTeam() || Player->GetTeam() >= NumLoadingTeams)
			{
				continue;
			}
			const APlayerController* Controller = Player->GetPlayerController();
			FWB_LoadingPlayerEntry& Entry = NewRoster.Players.AddDefaulted_GetRef();
			Entry.PlayerId = Player->GetPlayerId();
			Entry.DisplayName = FText::FromString(Player->GetPlayerName());
			Entry.TeamIndex = Player->GetTeam();
			Entry.Color = NewRoster.Teams[Entry.TeamIndex].Definition.IndicatorColor;
			Entry.bIsLocalToThisMachine = Controller && Controller->IsLocalController();
			Entry.Label = Entry.bIsLocalToThisMachine
				? FText::Format(Data->LocalPlayerLabelFormat, FText::AsNumber(Player->GetLocalDisplayIndex()))
				: FText::FromString(Player->GetPlayerName().Left(1).ToUpper());
			Entry.LoadState = Entry.bIsLocalToThisMachine && bLocalPlayersReady ? WBTags::Loading_State_Ready : WBTags::Loading_State_Connecting;
			++Counts[Entry.TeamIndex];
		}
	}
	NewRoster.Players.Sort([](const FWB_LoadingPlayerEntry& A, const FWB_LoadingPlayerEntry& B) { return A.PlayerId < B.PlayerId; });

	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	const int32 TeamSize = Rules ? Rules->MaxPlayersPerTeam : 0;
	AddBotCards(NewRoster, Counts, TeamSize, *Data);
	return NewRoster;
}

// ---- Debug ----

void UWB_LoadingScreenSubsystem::ShowFakeRoster(int32 NumHumans, int32 NumLocal)
{
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	if (!Data)
	{
		return;
	}
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	const int32 TeamSize = Rules ? Rules->MaxPlayersPerTeam : 0;
	NumHumans = FMath::Clamp(NumHumans, 0, TeamSize * NumLoadingTeams);
	NumLocal = FMath::Clamp(NumLocal, 0, FMath::Min(NumHumans, UWB_LocalPlayersSubsystem::MaxLocalSlots));

	const UWB_LaunchRulesData* LaunchRules = UWB_LaunchRulesData::GetLaunchRules();
	const UWB_MapInfo* MapInfo = LaunchRules && LaunchRules->Maps.Num() > 0 ? LaunchRules->Maps[0].Get() : nullptr;

	// Teams and map from the session builder (no human taken: the fake list replaces them).
	FWB_LoadingRoster Fake = BuildRosterFromSession(MapInfo, TArray<int32>(), false);
	Fake.Players.Reset();

	// Online humans cycle through every state so the cards can be checked (lot 3).
	const FGameplayTag OnlineStates[] = { WBTags::Loading_State_Loading, WBTags::Loading_State_Connecting, WBTags::Loading_State_Ready, WBTags::Loading_State_Dropped };
	const int32 OnlinePercents[] = { 64, -1, -1, -1 };
	int32 Counts[NumLoadingTeams] = { 0, 0 };
	for (int32 Index = 0; Index < NumHumans; ++Index)
	{
		const int32 TeamIndex = Index % NumLoadingTeams;
		const bool bLocal = Index < NumLocal;
		FWB_LoadingPlayerEntry& Entry = Fake.Players.AddDefaulted_GetRef();
		Entry.PlayerId = 100 + Index;
		Entry.DisplayName = FText::FromString(bLocal ? FString::Printf(TEXT("Local Player %d"), Index + 1) : FString::Printf(TEXT("Online Player With A Long Name %d"), Index + 1));
		Entry.TeamIndex = TeamIndex;
		Entry.Color = Fake.Teams.IsValidIndex(TeamIndex) ? Fake.Teams[TeamIndex].Definition.IndicatorColor : FLinearColor::White;
		Entry.bIsLocalToThisMachine = bLocal;
		Entry.Label = bLocal ? FText::Format(Data->LocalPlayerLabelFormat, FText::AsNumber(Index + 1)) : FText::FromString(TEXT("O"));
		const int32 StateIndex = bLocal ? 0 : (Index - NumLocal) % static_cast<int32>(UE_ARRAY_COUNT(OnlineStates));
		Entry.LoadState = bLocal ? WBTags::Loading_State_Ready : OnlineStates[StateIndex];
		Entry.LoadPercent = bLocal ? -1 : OnlinePercents[StateIndex];
		++Counts[TeamIndex];
	}
	AddBotCards(Fake, Counts, TeamSize, *Data);
	SetRoster(Fake);
	ShowLoadingScreen();
}

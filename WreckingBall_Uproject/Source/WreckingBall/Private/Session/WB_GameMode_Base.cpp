#include "Session/WB_GameMode_Base.h"

#include "Ball/Type/WB_BallSelectionSubsystem.h"
#include "Ball/Type/WB_BallType.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerStart.h"
#include "GameMapsSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Match/Roster/WB_TeamSpawnPoint.h"
#include "Misc/PackageName.h"
#include "Session/WB_GameState_Base.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionRulesData.h"
#include "Session/WB_SessionTags.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Session/WB_PlayerController.h"
#include "UI/Loading/WB_LoadingScreenData.h"
#include "UI/Loading/WB_LoadingScreenSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBSessionTravel, Log, All);

namespace
{
	/** URL option that tells the new GameMode where the session comes from: WBFrom=Hub or WBFrom=Match (a newer value replaces the old one). */
	const TCHAR* FromOption = TEXT("WBFrom");
	const TCHAR* FromHub = TEXT("Hub");

	/** URL option with the team colors of the match launch: WBColors=<team 0>-<team 1>, None without a launch (replaces an older value). */
	const TCHAR* ColorsOption = TEXT("WBColors");
	const TCHAR* NoColors = TEXT("None");

	const TCHAR* FromMatch = TEXT("Match");

	/** URL option with the number of the session travel (WBTravel=<n>): a loading report of an older trip is ignored. */
	const TCHAR* TravelOption = TEXT("WBTravel");

	/** Last session travel number given by this server process (0: none yet). */
	int32 GLastSessionTravelId = 0;

	/** Long package name of MapName: kept when it starts with '/', otherwise searched among the maps of the project. Empty when not found. */
	FString ResolveMapPath(const FString& MapName)
	{
		FString LongName = MapName;
		if (!MapName.StartsWith(TEXT("/")) && !FPackageName::SearchForPackageOnDisk(MapName + FPackageName::GetMapPackageExtension(), &LongName))
		{
			return FString();
		}
		return FPackageName::DoesPackageExist(LongName) ? LongName : FString();
	}

	AWB_GameMode_Base* GetSessionGameMode(UWorld* World)
	{
		AWB_GameMode_Base* GameMode = World ? World->GetAuthGameMode<AWB_GameMode_Base>() : nullptr;
		if (!GameMode)
		{
			UE_LOG(LogWBSessionTravel, Warning, TEXT("No AWB_GameMode_Base on this machine (client, or another GameMode): no travel."));
		}
		return GameMode;
	}

	FAutoConsoleCommandWithWorldAndArgs GTravelToMatchCommand(
		TEXT("WB.Hub.TravelToMatch"),
		TEXT("WB.Hub.TravelToMatch <Map>: the session leaves for the match map <Map> (name or /Game/... path), teams split in turn (D4)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (Args.Num() < 1)
			{
				UE_LOG(LogWBSessionTravel, Warning, TEXT("WB.Hub.TravelToMatch: give the map, for example WB.Hub.TravelToMatch Lv_000_Test."));
				return;
			}
			if (AWB_GameMode_Base* GameMode = GetSessionGameMode(World))
			{
				GameMode->TravelToMatch(Args[0]);
			}
		}));

	FAutoConsoleCommandWithWorld GReturnToHubCommand(
		TEXT("WB.Match.ReturnToHub"),
		TEXT("WB.Match.ReturnToHub: the session goes back to the hub, everyone in the house (D5)."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (AWB_GameMode_Base* GameMode = GetSessionGameMode(World))
			{
				GameMode->ReturnToHub();
			}
		}));

	FAutoConsoleCommandWithWorld GReplayMatchCommand(
		TEXT("WB.Match.Replay"),
		TEXT("WB.Match.Replay: plays the same match again, same map, teams and team colors (match reached from the hub only)."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (AWB_GameMode_Base* GameMode = GetSessionGameMode(World))
			{
				GameMode->ReplayMatch();
			}
		}));
}

AWB_GameMode_Base::AWB_GameMode_Base()
{
	PlayerStateClass = AWB_PlayerState::StaticClass();
	GameStateClass = AWB_GameState_Base::StaticClass();
	// The PlayerStates (team, look, chosen ball) must survive the travel hub <-> match.
	bUseSeamlessTravel = true;
}

AWB_GameState_Base* AWB_GameMode_Base::GetSessionGameState() const
{
	return GetGameState<AWB_GameState_Base>();
}

bool AWB_GameMode_Base::IsJoinLocked() const
{
	const AWB_GameState_Base* SessionState = GetSessionGameState();
	return SessionState && SessionState->IsJoinLocked();
}

void AWB_GameMode_Base::SetJoinLocked(bool bLocked)
{
	if (AWB_GameState_Base* SessionState = GetSessionGameState())
	{
		SessionState->SetJoinLocked(bLocked);
	}
}

bool AWB_GameMode_Base::CanAcceptNewHuman() const
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	const AWB_GameState_Base* SessionState = GetSessionGameState();
	if (!Rules || !SessionState)
	{
		return false;
	}
	return !SessionState->IsJoinLocked() && SessionState->GetHumanCount() < Rules->MaxHumansPerSession;
}

void AWB_GameMode_Base::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (ErrorMessage.IsEmpty() && !CanAcceptNewHuman())
	{
		ErrorMessage = IsJoinLocked() ? TEXT("A match is about to start.") : TEXT("The session is full.");
	}
}

// ---- Travel ----

AActor* AWB_GameMode_Base::ChoosePlayerStart_Implementation(AController* Player)
{
	AActor* Start = Super::ChoosePlayerStart_Implementation(Player);
	if (Start && Start->IsA<APlayerStart>())
	{
		return Start;
	}
	const AWB_PlayerState* PlayerState = Player ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	const int32 Team = PlayerState && PlayerState->HasTeam() ? PlayerState->GetTeam() : 0;
	if (AWB_TeamSpawnPoint* SpawnPoint = AWB_TeamSpawnPoint::FindForTeam(this, Team))
	{
		return SpawnPoint;
	}
	return Start;
}

void AWB_GameMode_Base::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	const FString From = UGameplayStatics::ParseOption(Options, FromOption);
	bArrivedFromHub = From == FromHub;
	bArrivedFromMatch = From == FromMatch;
	SessionTravelId = FCString::Atoi(*UGameplayStatics::ParseOption(Options, TravelOption));

	LaunchedTeamColors.Reset();
	FString Color0, Color1;
	if (UGameplayStatics::ParseOption(Options, ColorsOption).Split(TEXT("-"), &Color0, &Color1))
	{
		LaunchedTeamColors = { FCString::Atoi(*Color0), FCString::Atoi(*Color1) };
	}
}

void AWB_GameMode_Base::InitGameState()
{
	Super::InitGameState();
	// The GameState is new on each map: a match reached from the hub stays closed to arrivals; the hub reopens them (D5).
	SetJoinLocked(bArrivedFromHub);
	if (AWB_GameState_Base* SessionState = GetSessionGameState())
	{
		SessionState->SetTeamColors(LaunchedTeamColors);
		SessionState->SetSessionTravelId(SessionTravelId);
	}
	if (bArrivedFromHub || bArrivedFromMatch)
	{
		StartWaitingForPlayers();
	}
}

void AWB_GameMode_Base::GetSeamlessTravelActorList(bool bToTransition, TArray<AActor*>& ActorList)
{
	if (bToTransition && GameState)
	{
		// Out of the PlayerArray, not only out of ActorList: the GameState travels to the transition map and must not point to PlayerStates left behind.
		const TArray<TObjectPtr<APlayerState>> Players = GameState->PlayerArray;
		for (APlayerState* Player : Players)
		{
			if (Player && Player->IsABot())
			{
				GameState->RemovePlayerState(Player);
			}
		}
	}
	Super::GetSeamlessTravelActorList(bToTransition, ActorList);
}

bool AWB_GameMode_Base::TravelToMatch(const FString& MapName)
{
	const FString MapPath = ResolveMapPath(MapName);
	if (MapPath.IsEmpty())
	{
		UE_LOG(LogWBSessionTravel, Warning, TEXT("TravelToMatch: map '%s' not found, no travel."), *MapName);
		return false;
	}
	if (!UWB_SessionRulesData::GetSessionRules())
	{
		return false;
	}
	SetJoinLocked(true);
	AssignHumanTeams();
	return StartSessionTravel(MapPath, FromHub);
}

bool AWB_GameMode_Base::TravelToLaunchedMatch(const FString& MapName, const TArray<int32>& TeamColors)
{
	const FString MapPath = ResolveMapPath(MapName);
	if (MapPath.IsEmpty())
	{
		UE_LOG(LogWBSessionTravel, Warning, TEXT("TravelToLaunchedMatch: map '%s' not found, no travel."), *MapName);
		return false;
	}
	SetJoinLocked(true);
	return StartSessionTravel(MapPath, FromHub, TeamColors);
}

bool AWB_GameMode_Base::ReplayMatch()
{
	const UWorld* World = GetWorld();
	const AWB_GameState_Base* SessionState = GetSessionGameState();
	if (!bArrivedFromHub || !World || !SessionState)
	{
		UE_LOG(LogWBSessionTravel, Warning, TEXT("ReplayMatch: this map was not reached from the hub, no rematch."));
		return false;
	}
	// The teams stay in the PlayerStates: no new split (AssignHumanTeams).
	return StartSessionTravel(UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()), FromHub, SessionState->GetTeamColors());
}

bool AWB_GameMode_Base::ReturnToHub()
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!Rules)
	{
		return false;
	}
	if (Rules->HubMap.IsNull())
	{
		UE_LOG(LogWBSessionTravel, Warning, TEXT("ReturnToHub: DA_SessionRules HubMap is empty, no travel."));
		return false;
	}
	return StartSessionTravel(Rules->HubMap.GetLongPackageName(), FromMatch);
}

bool AWB_GameMode_Base::StartSessionTravel(const FString& MapPath, const TCHAR* From, const TArray<int32>& TeamColors)
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	UWorld* World = GetWorld();
	if (!Rules || !World)
	{
		return false;
	}
	if (Rules->TransitionMap.IsNull())
	{
		UE_LOG(LogWBSessionTravel, Warning, TEXT("DA_SessionRules TransitionMap is empty: the engine crosses an empty temporary world."));
	}
	// The engine reads its transition map from the project maps settings: the session rules are the only place that sets it.
	GetMutableDefault<UGameMapsSettings>()->TransitionMap = Rules->TransitionMap.ToSoftObjectPath();

	// Every human is on his way until his machine reports the new map loaded (the loading screen shows it).
	bWaitingForPlayers = false;
	GetWorldTimerManager().ClearTimer(LoadWaitTimer);
	if (GameState)
	{
		for (APlayerState* Player : GameState->PlayerArray)
		{
			AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player);
			if (WBPlayer && !WBPlayer->IsABot())
			{
				WBPlayer->SetLoadState(WBTags::Loading_State_Connecting);
			}
		}
	}

	// The loading screen of every machine shows before the travel (the client RPCs leave before the travel on the same channel).
	const bool bReturnToHub = FCString::Strcmp(From, FromMatch) == 0;
	const EWB_LoadingScreenKind Kind = bReturnToHub ? EWB_LoadingScreenKind::ReturnToHub : EWB_LoadingScreenKind::Match;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		AWB_PlayerController* Player = Cast<AWB_PlayerController>(It->Get());
		if (Player && !Player->IsLocalController())
		{
			Player->ClientPrepareSessionTravel(FName(*MapPath), TeamColors, bReturnToHub);
		}
	}
	if (UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this))
	{
		Loading->ShowForSessionTravel(FName(*MapPath), TeamColors, Kind);
	}

	const int32 TravelId = ++GLastSessionTravelId;
	const FString Colors = TeamColors.Num() == 2 ? FString::Printf(TEXT("%d-%d"), TeamColors[0], TeamColors[1]) : FString(NoColors);
	const FString URL = FString::Printf(TEXT("%s?%s=%s?%s=%s?%s=%d"), *MapPath, FromOption, From, ColorsOption, *Colors, TravelOption, TravelId);
	UE_LOG(LogWBSessionTravel, Log, TEXT("Session travel to %s."), *URL);
	// Relative: the network clients follow the server and the session options (listen...) are kept; WBFrom replaces its previous value.
	return World->ServerTravel(URL, false);
}

void AWB_GameMode_Base::AssignHumanTeams()
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	const AGameStateBase* State = GameState;
	if (!Rules || !State)
	{
		return;
	}
	constexpr int32 NumLaunchedTeams = 2;
	int32 Counts[NumLaunchedTeams] = { 0, 0 };
	int32 Turn = 0;
	for (APlayerState* Player : State->PlayerArray)
	{
		AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player);
		if (!WBPlayer || WBPlayer->IsABot())
		{
			continue;
		}
		int32 Team = Turn % NumLaunchedTeams;
		if (Counts[Team] >= Rules->MaxPlayersPerTeam)
		{
			Team = 1 - Team;
		}
		if (Counts[Team] >= Rules->MaxPlayersPerTeam)
		{
			UE_LOG(LogWBSessionTravel, Warning, TEXT("D4: both teams are full (MaxPlayersPerTeam %d), %s gets no team."), Rules->MaxPlayersPerTeam, *WBPlayer->GetPlayerName());
			WBPlayer->SetTeam(-1);
			continue;
		}
		WBPlayer->SetTeam(Team);
		++Counts[Team];
		++Turn;
		UE_LOG(LogWBSessionTravel, Log, TEXT("D4: %s -> team %d."), *WBPlayer->GetPlayerName(), Team);
	}
}

APawn* AWB_GameMode_Base::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	if (!Cast<AWB_TeamSpawnPoint>(StartSpot))
	{
		return Super::SpawnDefaultPawnFor_Implementation(NewPlayer, StartSpot);
	}
	UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
	const ACharacter* CharacterDefaults = PawnClass ? Cast<ACharacter>(PawnClass->GetDefaultObject()) : nullptr;
	const float HalfHeight = CharacterDefaults && CharacterDefaults->GetCapsuleComponent() ? CharacterDefaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
	// 1 cm of clearance above the floor (technical, no gameplay effect): the roster puts the character exactly on its place afterwards.
	const FTransform SpawnTransform(StartSpot->GetActorRotation(), StartSpot->GetActorLocation() + FVector(0.f, 0.f, HalfHeight + 1.f));

	FActorSpawnParameters SpawnInfo;
	SpawnInfo.Instigator = GetInstigator();
	SpawnInfo.ObjectFlags |= RF_Transient;
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(PawnClass, SpawnTransform, SpawnInfo);
	if (!Pawn)
	{
		UE_LOG(LogWBSessionTravel, Warning, TEXT("Could not spawn %s at the team spawn point %s."), *GetNameSafe(PawnClass), *StartSpot->GetName());
	}
	return Pawn;
}

// ---- Match content ----

UWB_BallType* AWB_GameMode_Base::PickMatchBallType() const
{
	if (!bArrivedFromHub)
	{
		// Legacy (D2, removed at H10): the choices of the old menu slots.
		return UWB_BallSelectionSubsystem::PickMatchBallType(this);
	}
	TArray<UWB_BallType*> Chosen;
	if (GameState)
	{
		for (APlayerState* Player : GameState->PlayerArray)
		{
			const AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player);
			if (WBPlayer && !WBPlayer->IsABot() && WBPlayer->GetChosenBall())
			{
				Chosen.Add(WBPlayer->GetChosenBall());
			}
		}
	}
	return Chosen.Num() > 0 ? Chosen[FMath::RandRange(0, Chosen.Num() - 1)] : nullptr;
}

FWB_PlayerLook AWB_GameMode_Base::PickBotLook() const
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!Rules)
	{
		return FWB_PlayerLook();
	}
	return Rules->BotLookPresets.Num() > 0 ? Rules->BotLookPresets[FMath::RandRange(0, Rules->BotLookPresets.Num() - 1)] : Rules->DefaultPlayerLook;
}

// ---- Loading ----

void AWB_GameMode_Base::StartWaitingForPlayers()
{
	AWB_GameState_Base* SessionState = GetSessionGameState();
	if (!SessionState)
	{
		return;
	}
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	if (!Data)
	{
		UE_LOG(LogWBSessionTravel, Warning, TEXT("DA_LoadingScreen_Default is missing: the map does not wait for its players."));
		return;
	}
	bWaitingForPlayers = true;
	ArrivedPlayers.Reset();
	SessionState->SetAllPlayersLoaded(false);
	SessionState->SetLoadingOver(false);
	GetWorldTimerManager().SetTimer(LoadWaitTimer, this, &AWB_GameMode_Base::HandleLoadWaitTimeout, Data->MaxWaitTime, false);
	UE_LOG(LogWBSessionTravel, Log, TEXT("Waiting for the players (at most %.0f s)."), Data->MaxWaitTime);
	// Nobody to wait for (no human brought by the travel): the timer stays harmless, the check ends the wait at the first report or logout.
}

void AWB_GameMode_Base::ReportPlayerLoadProgress(AController* Player, int32 Percent)
{
	AWB_PlayerState* WBPlayer = bWaitingForPlayers && Player ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	if (WBPlayer && WBPlayer->IsLoadPending())
	{
		WBPlayer->SetLoadState(WBTags::Loading_State_Loading, Percent);
	}
}

void AWB_GameMode_Base::ReportPlayerArrived(AController* Player, int32 TravelId)
{
	AWB_PlayerState* WBPlayer = bWaitingForPlayers && Player && TravelId == SessionTravelId ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	if (!WBPlayer || !WBPlayer->IsLoadPending())
	{
		return;
	}
	ArrivedPlayers.Add(Player);
	WBPlayer->SetLoadState(WBTags::Loading_State_Loading, 100);
	UE_LOG(LogWBSessionTravel, Log, TEXT("%s reached the map, waiting for his first complete image."), *WBPlayer->GetPlayerName());
}

void AWB_GameMode_Base::ReportPlayerLoaded(AController* Player, int32 TravelId)
{
	if (bWaitingForPlayers && Player && TravelId != SessionTravelId)
	{
		UE_LOG(LogWBSessionTravel, Log, TEXT("%s: loading report of trip %d ignored (this map is trip %d)."), *GetNameSafe(Player), TravelId, SessionTravelId);
		return;
	}
	AWB_PlayerState* WBPlayer = bWaitingForPlayers && Player ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	if (!WBPlayer || !WBPlayer->IsLoadPending())
	{
		return;
	}
	WBPlayer->SetLoadState(WBTags::Loading_State_Ready, 100);
	UE_LOG(LogWBSessionTravel, Log, TEXT("%s loaded the map."), *WBPlayer->GetPlayerName());
	CheckAllPlayersLoaded();
}

void AWB_GameMode_Base::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
	if (bWaitingForPlayers)
	{
		// The PlayerState leaves the GameState after the logout: check on the next frame.
		GetWorldTimerManager().SetTimerForNextTick(this, &AWB_GameMode_Base::CheckAllPlayersLoaded);
	}
}

void AWB_GameMode_Base::CheckAllPlayersLoaded()
{
	if (!bWaitingForPlayers || !GameState)
	{
		return;
	}
	for (const APlayerState* Player : GameState->PlayerArray)
	{
		const AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player);
		if (WBPlayer && !WBPlayer->IsABot() && !WBPlayer->IsInactive() && WBPlayer->IsLoadPending())
		{
			return;
		}
	}
	FinishWaitingForPlayers();
}

void AWB_GameMode_Base::HandleLoadWaitTimeout()
{
	if (!bWaitingForPlayers || !GameState)
	{
		return;
	}
	bool bHostStillLoading = false;
	const TArray<TObjectPtr<APlayerState>> Players = GameState->PlayerArray;
	for (APlayerState* Player : Players)
	{
		AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player);
		if (!WBPlayer || WBPlayer->IsABot() || !WBPlayer->IsLoadPending())
		{
			continue;
		}
		APlayerController* Controller = WBPlayer->GetPlayerController();
		if (Controller && Controller->IsLocalController())
		{
			// A player of the server's machine is never forced Ready: the match must not start on an incomplete image (its screen handles a stall).
			UE_LOG(LogWBSessionTravel, Warning, TEXT("%s (this machine) has no complete image yet: the wait goes on."), *WBPlayer->GetPlayerName());
			bHostStillLoading = true;
			continue;
		}
		if (Controller && ArrivedPlayers.Contains(Controller))
		{
			// He has the map, only his image is late: let in, his own screen stays until it is ready.
			UE_LOG(LogWBSessionTravel, Warning, TEXT("%s reached the map but his image is not ready in time: let in."), *WBPlayer->GetPlayerName());
			WBPlayer->SetLoadState(WBTags::Loading_State_Ready, 100);
			continue;
		}
		UE_LOG(LogWBSessionTravel, Warning, TEXT("%s did not load the map in time: dropped."), *WBPlayer->GetPlayerName());
		WBPlayer->SetLoadState(WBTags::Loading_State_Dropped);
		if (Controller && GameSession)
		{
			GameSession->KickPlayer(Controller, NSLOCTEXT("WB_Loading", "LoadTimeout", "The map took too long to load."));
		}
	}
	if (!bHostStillLoading)
	{
		FinishWaitingForPlayers();
	}
}

void AWB_GameMode_Base::FinishWaitingForPlayers()
{
	bWaitingForPlayers = false;
	GetWorldTimerManager().ClearTimer(LoadWaitTimer);

	// The roster is built when the server's map starts, with its local players only: a player of another machine arrives later and takes a bot's place.
	UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this);
	if (Roster && Roster->IsRosterBuilt())
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Player = It->Get();
			if (Player && !Player->IsLocalController() && Roster->AddHumanCharacter(Player))
			{
				UE_LOG(LogWBSessionTravel, Log, TEXT("%s joins the match roster (%d bot(s) left)."), *GetNameSafe(Player), Roster->GetBotCount());
			}
		}
	}

	AWB_GameState_Base* SessionState = GetSessionGameState();
	if (!SessionState)
	{
		return;
	}
	SessionState->SetAllPlayersLoaded(true);
	// The match starts once the screen of the server has faded out (it hides by itself now that every player is loaded).
	UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this);
	if (Loading && Loading->IsLoadingScreenShown())
	{
		Loading->OnLoadingScreenHidden.AddUniqueDynamic(this, &AWB_GameMode_Base::HandleServerLoadingScreenHidden);
		return;
	}
	SessionState->SetLoadingOver(true);
}

void AWB_GameMode_Base::HandleServerLoadingScreenHidden()
{
	if (UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this))
	{
		Loading->OnLoadingScreenHidden.RemoveDynamic(this, &AWB_GameMode_Base::HandleServerLoadingScreenHidden);
	}
	if (AWB_GameState_Base* SessionState = GetSessionGameState())
	{
		SessionState->SetLoadingOver(true);
	}
}

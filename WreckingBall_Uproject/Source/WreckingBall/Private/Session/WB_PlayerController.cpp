#include "Session/WB_PlayerController.h"

#include "Camera/Hub/WB_HubLeashComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Hub/WB_HubGameMode.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/WB_GameMode_Base.h"
#include "Session/WB_GameState_Base.h"
#include "Session/WB_PlayerRequestComponent.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionRulesData.h"
#include "Session/WB_SessionTags.h"
#include "UI/Loading/WB_LoadingScreenData.h"
#include "UI/Loading/WB_LoadingScreenSubsystem.h"
#include "UObject/UObjectGlobals.h"

bool AWB_PlayerController::PressSwitchOrPass()
{
	if (UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this))
	{
		return Roster->SwitchOrPass(this);
	}
	// A panel of a shared screen decides when its player is done: the keyboard pass key (Tab) must not close the station for everybody.
	const UWB_LocalPlayersSubsystem* LocalPlayers = GetGameInstance() ? GetGameInstance()->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	if (LocalPlayers && LocalPlayers->HasColumn(GetLocalPlayer()))
	{
		return false;
	}
	// Hub: a station comes before the pass (provisional interaction, the 3D prompt comes in H1).
	if (UWB_PlayerRequestComponent* Requests = FindComponentByClass<UWB_PlayerRequestComponent>())
	{
		if (AWB_HubStation_Base::FindStationOf(this, PlayerState))
		{
			Requests->RequestLeaveStation();
			return true;
		}
		if (AWB_HubStation_Base* Station = AWB_HubStation_Base::FindStationInReach(GetPawn()))
		{
			Requests->RequestEnterStation(Station);
			return true;
		}
	}
	UWB_PlayerCommandComponent* Commands = GetPawn() ? GetPawn()->FindComponentByClass<UWB_PlayerCommandComponent>() : nullptr;
	return Commands && Commands->PressPass();
}

bool AWB_PlayerController::ReleaseSwitchOrPass()
{
	if (UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this))
	{
		return Roster->ReleaseSwitchOrPass(this);
	}
	if (AWB_HubStation_Base::FindStationOf(this, PlayerState))
	{
		return false;
	}
	UWB_PlayerCommandComponent* Commands = GetPawn() ? GetPawn()->FindComponentByClass<UWB_PlayerCommandComponent>() : nullptr;
	return Commands && Commands->ReleasePass();
}

void AWB_PlayerController::Destroyed()
{
	// The engine destroys the pawn of a leaving player at once (PawnLeavingGame) or leaves it alone (local player).
	// When the GameMode takes the departure, the pawn is released first, so the GameMode decides when it goes.
	APawn* LeavingPawn = GetPawn();
	AWB_GameMode_Base* GameMode = LeavingPawn && HasAuthority() && GetWorld() ? GetWorld()->GetAuthGameMode<AWB_GameMode_Base>() : nullptr;
	if (GameMode && GameMode->HandlePawnLeaving(this, LeavingPawn))
	{
		UnPossess();
	}
	Super::Destroyed();
}

// ---- Hub entry walk ----

void AWB_PlayerController::ClientWalkToEntryAnchor_Implementation(FVector_NetQuantize AnchorLocation)
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!Rules || !GetWorld())
	{
		// Without the session rules there is no walk: the control comes at once.
		ServerEntryWalkDone();
		return;
	}
	bEntryWalking = true;
	EntryWalkAnchor = AnchorLocation;
	EntryWalkEndTime = GetWorld()->GetTimeSeconds() + Rules->EntryWalkMaxDuration;
}

void AWB_PlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (bEntryWalking)
	{
		TickEntryWalk();
	}
	// Hub: P2 to P4 cannot walk out of the image. After the inputs, before the movement of the pawn.
	UWB_HubLeashComponent::FilterMoveInput(GetPawn());
	TickLoadReport(DeltaTime);
}

// ---- Loading ----

void AWB_PlayerController::TickLoadReport(float DeltaTime)
{
	UWorld* World = GetWorld();
	const AWB_PlayerState* WBPlayerState = GetPlayerState<AWB_PlayerState>();
	if (!World || !WBPlayerState || !WBPlayerState->IsLoadPending())
	{
		LastReportedLoadPercent = -1;
		return;
	}

	// Arrived: the final map is loaded (no seamless travel in progress) and the server's GameState replicated.
	const AWB_GameState_Base* SessionState = World->GetGameState<AWB_GameState_Base>();
	if (!World->IsInSeamlessTravel() && SessionState && World->HasBegunPlay())
	{
		const int32 TravelId = SessionState->GetSessionTravelId();
		if (ArrivalReportedWorld != World)
		{
			ArrivalReportedWorld = World;
			ServerReportArrived(TravelId);
		}
		// Ready only with a complete first image (one check per machine, shared by its local players).
		UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this);
		const bool bImageReady = !Loading || Loading->UpdateImageReadiness(World) == EWB_ImageReadiness::Ready;
		if (bImageReady && LoadReportedWorld != World)
		{
			LoadReportedWorld = World;
			ServerReportLoaded(TravelId);
		}
		return;
	}

	// On the way: the percentage, limited in rate and in step (unreliable RPC).
	const UWB_LoadingScreenData* Data = UWB_LoadingScreenData::GetLoadingScreenData();
	if (!Data)
	{
		return;
	}
	LoadReportCountdown -= FApp::GetDeltaTime();
	if (LoadReportCountdown > 0.f)
	{
		return;
	}
	LoadReportCountdown = Data->ProgressReportInterval;
	const int32 Percent = ReadMapLoadPercent();
	if (Percent < 0 || (LastReportedLoadPercent >= 0 && Percent - LastReportedLoadPercent < Data->ProgressReportStep && Percent < 100))
	{
		return;
	}
	LastReportedLoadPercent = Percent;
	ServerReportLoadProgress(static_cast<uint8>(Percent));
	// The own card moves at once, without waiting for the server's answer.
	if (UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this))
	{
		Loading->SetPlayerLoadState(WBPlayerState->GetPlayerId(), WBTags::Loading_State_Loading, Percent);
	}
}

int32 AWB_PlayerController::ReadMapLoadPercent() const
{
	// The destination of the seamless travel in progress, else the map of the loading screen.
	FName MapPackage = NAME_None;
	const FWorldContext* Context = GEngine && GetWorld() ? GEngine->GetWorldContextFromWorld(GetWorld()) : nullptr;
	if (Context && Context->SeamlessTravelHandler.IsInTransition())
	{
		MapPackage = FName(*Context->SeamlessTravelHandler.GetDestinationMapName());
	}
	if (MapPackage.IsNone())
	{
		const UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this);
		MapPackage = Loading ? Loading->GetRoster().MapPackageName : NAME_None;
	}
	if (MapPackage.IsNone())
	{
		return -1;
	}
	float Percent = GetAsyncLoadPercentage(MapPackage);
	// PIE loads the map under a prefixed package name (UEDPIE_<n>_).
	const int32 PIEInstance = GetWorld() ? GetWorld()->GetOutermost()->GetPIEInstanceID() : INDEX_NONE;
	if (Percent < 0.f && PIEInstance != INDEX_NONE)
	{
		Percent = GetAsyncLoadPercentage(FName(*UWorld::ConvertToPIEPackageName(MapPackage.ToString(), PIEInstance)));
	}
	return Percent < 0.f ? -1 : FMath::Clamp(FMath::FloorToInt32(Percent), 0, 100);
}

void AWB_PlayerController::ServerReportLoadProgress_Implementation(uint8 Percent)
{
	if (AWB_GameMode_Base* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWB_GameMode_Base>() : nullptr)
	{
		GameMode->ReportPlayerLoadProgress(this, Percent);
	}
}

void AWB_PlayerController::ServerReportArrived_Implementation(int32 TravelId)
{
	if (AWB_GameMode_Base* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWB_GameMode_Base>() : nullptr)
	{
		GameMode->ReportPlayerArrived(this, TravelId);
	}
}

void AWB_PlayerController::ServerReportLoaded_Implementation(int32 TravelId)
{
	if (AWB_GameMode_Base* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWB_GameMode_Base>() : nullptr)
	{
		GameMode->ReportPlayerLoaded(this, TravelId);
	}
}

void AWB_PlayerController::ClientPrepareSessionTravel_Implementation(FName MapPackage, const TArray<int32>& TeamColors, bool bReturnToHub)
{
	if (UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this))
	{
		Loading->ShowForSessionTravel(MapPackage, TeamColors, bReturnToHub ? EWB_LoadingScreenKind::ReturnToHub : EWB_LoadingScreenKind::Match);
	}
}

void AWB_PlayerController::TickEntryWalk()
{
	APawn* ControlledPawn = GetPawn();
	const AWB_PlayerState* WBPlayerState = GetPlayerState<AWB_PlayerState>();
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	// The walk belongs to the entry: it stops when the player is no longer entering (left, travelled).
	if (!ControlledPawn || !WBPlayerState || !Rules || WBPlayerState->GetHubPresence() != WBTags::Hub_Presence_Entering
		|| GetWorld()->GetTimeSeconds() >= EntryWalkEndTime)
	{
		EndEntryWalk();
		return;
	}
	const FVector ToAnchor = (EntryWalkAnchor - ControlledPawn->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	if (ToAnchor.Size() <= Rules->EntryWalkAcceptanceRadius)
	{
		EndEntryWalk();
		return;
	}
	// bForce: the walk is not the player's input, it goes through while his inputs are blocked.
	ControlledPawn->AddMovementInput(ToAnchor.GetSafeNormal(), 1.f, true);
}

void AWB_PlayerController::EndEntryWalk()
{
	bEntryWalking = false;
	ServerEntryWalkDone();
}

void AWB_PlayerController::ServerEntryWalkDone_Implementation()
{
	if (AWB_HubGameMode* HubGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWB_HubGameMode>() : nullptr)
	{
		HubGameMode->NotifyEntryWalkDone(this);
	}
}

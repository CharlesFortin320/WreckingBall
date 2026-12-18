#include "Session/WB_PlayerRequestComponent.h"

#include "Ball/Type/WB_BallType.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Hub/Launch/WB_LaunchFlowComponent.h"
#include "Hub/Recall/WB_HubRecallComponent.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Hub/WB_HubGameMode.h"
#include "TimerManager.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/Profile/WB_ProfileSubsystem.h"
#include "Session/WB_PlayerState.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBPlayerRequests, Log, All);

UWB_PlayerRequestComponent::UWB_PlayerRequestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UWB_PlayerRequestComponent::BeginPlay()
{
	Super::BeginPlay();

	const APlayerController* PlayerController = GetPlayerController();
	if (!PlayerController || !PlayerController->IsLocalPlayerController())
	{
		return;
	}
	if (UWB_ProfileSubsystem* Profile = PlayerController->GetGameInstance()->GetSubsystem<UWB_ProfileSubsystem>())
	{
		Profile->OnLocalProfileChanged.AddUniqueDynamic(this, &UWB_PlayerRequestComponent::HandleLocalProfileChanged);
	}
	// A local player added during play gets its PlayerController before the engine links them (SetPlayer comes right after BeginPlay).
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		SendLocalProfile();
	}));
}

void UWB_PlayerRequestComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const APlayerController* PlayerController = GetPlayerController();
	const UGameInstance* GameInstance = PlayerController ? PlayerController->GetGameInstance() : nullptr;
	if (UWB_ProfileSubsystem* Profile = GameInstance ? GameInstance->GetSubsystem<UWB_ProfileSubsystem>() : nullptr)
	{
		Profile->OnLocalProfileChanged.RemoveDynamic(this, &UWB_PlayerRequestComponent::HandleLocalProfileChanged);
	}
	Super::EndPlay(EndPlayReason);
}

APlayerController* UWB_PlayerRequestComponent::GetPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

int32 UWB_PlayerRequestComponent::GetLocalIndex() const
{
	const APlayerController* PlayerController = GetPlayerController();
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	const UWB_LocalPlayersSubsystem* LocalPlayers = LocalPlayer ? PlayerController->GetGameInstance()->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	const int32 DisplayIndex = LocalPlayers ? LocalPlayers->GetLocalDisplayIndex(LocalPlayer) : 0;
	return DisplayIndex > 0 ? DisplayIndex - 1 : INDEX_NONE;
}

void UWB_PlayerRequestComponent::SendLocalProfile()
{
	const int32 LocalIndex = GetLocalIndex();
	const APlayerController* PlayerController = GetPlayerController();
	const UWB_ProfileSubsystem* Profile = PlayerController ? PlayerController->GetGameInstance()->GetSubsystem<UWB_ProfileSubsystem>() : nullptr;
	if (LocalIndex == INDEX_NONE || !Profile)
	{
		UE_LOG(LogWBPlayerRequests, Warning, TEXT("SendLocalProfile: %s is not a known local player, nothing sent."), *GetNameSafe(GetOwner()));
		return;
	}
	RequestSetLocalDisplayIndex(LocalIndex + 1);
	RequestSetLook(Profile->GetLocalPlayerLook(LocalIndex));
	RequestSetBall(Profile->GetLocalPlayerBall(LocalIndex));
}

void UWB_PlayerRequestComponent::HandleLocalProfileChanged(int32 LocalIndex)
{
	if (LocalIndex == GetLocalIndex())
	{
		SendLocalProfile();
	}
}

// ---- Requests ----

void UWB_PlayerRequestComponent::RequestSetLook(const FWB_PlayerLook& Look)
{
	ServerSetLook(Look);
}

void UWB_PlayerRequestComponent::RequestSetBall(UWB_BallType* Ball)
{
	ServerSetBall(Ball);
}

void UWB_PlayerRequestComponent::RequestSetLocalDisplayIndex(int32 DisplayIndex)
{
	ServerSetLocalDisplayIndex(DisplayIndex);
}

void UWB_PlayerRequestComponent::RequestEnterStation(AWB_HubStation_Base* Station)
{
	ServerEnterStation(Station);
}

void UWB_PlayerRequestComponent::RequestLeaveStation()
{
	ServerLeaveStation();
}

void UWB_PlayerRequestComponent::RequestStationAction(FGameplayTag Action)
{
	ServerStationAction(Action);
}

void UWB_PlayerRequestComponent::RequestProposeMatch()
{
	ServerProposeMatch();
}

void UWB_PlayerRequestComponent::RequestLaunchVote(bool bAccept)
{
	ServerLaunchVote(bAccept);
}

void UWB_PlayerRequestComponent::RequestMoveTeam(int32 Direction)
{
	ServerMoveTeam(Direction);
}

void UWB_PlayerRequestComponent::RequestCycleTeamColor(int32 Direction)
{
	ServerCycleTeamColor(Direction);
}

void UWB_PlayerRequestComponent::RequestCycleMap(int32 Direction)
{
	ServerCycleMap(Direction);
}

void UWB_PlayerRequestComponent::RequestSetLaunchReady(bool bReady)
{
	ServerSetLaunchReady(bReady);
}

void UWB_PlayerRequestComponent::RequestHubRecall(FVector Center)
{
	ServerHubRecall(Center);
}

void UWB_PlayerRequestComponent::RequestFinishHubRecall()
{
	ServerFinishHubRecall();
}

// ---- Server side ----

void UWB_PlayerRequestComponent::ServerHubRecall_Implementation(FVector_NetQuantize Center)
{
	if (const AWB_HubGameMode* HubGameMode = GetWorld()->GetAuthGameMode<AWB_HubGameMode>())
	{
		HubGameMode->GetRecall()->RequestRecall(GetPlayerController(), Center);
	}
}

void UWB_PlayerRequestComponent::ServerFinishHubRecall_Implementation()
{
	if (const AWB_HubGameMode* HubGameMode = GetWorld()->GetAuthGameMode<AWB_HubGameMode>())
	{
		HubGameMode->GetRecall()->FinishRecall(GetPlayerController(), false);
	}
}

AWB_PlayerState* UWB_PlayerRequestComponent::GetServerPlayerState(const TCHAR* Request) const
{
	const APlayerController* PlayerController = GetPlayerController();
	AWB_PlayerState* PlayerState = PlayerController ? PlayerController->GetPlayerState<AWB_PlayerState>() : nullptr;
	if (!PlayerState)
	{
		UE_LOG(LogWBPlayerRequests, Warning, TEXT("%s refused: %s has no AWB_PlayerState."), Request, *GetNameSafe(GetOwner()));
	}
	return PlayerState;
}

void UWB_PlayerRequestComponent::ServerSetLook_Implementation(const FWB_PlayerLook& Look)
{
	if (Look.Version < 1)
	{
		UE_LOG(LogWBPlayerRequests, Warning, TEXT("RequestSetLook refused: look version %d is not valid."), Look.Version);
		return;
	}
	if (AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestSetLook")))
	{
		PlayerState->SetLook(Look);
	}
}

void UWB_PlayerRequestComponent::ServerSetBall_Implementation(UWB_BallType* Ball)
{
	if (AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestSetBall")))
	{
		PlayerState->SetChosenBall(Ball);
	}
}

void UWB_PlayerRequestComponent::ServerSetLocalDisplayIndex_Implementation(int32 DisplayIndex)
{
	if (DisplayIndex < 1 || DisplayIndex > UWB_LocalPlayersSubsystem::MaxLocalSlots)
	{
		UE_LOG(LogWBPlayerRequests, Warning, TEXT("RequestSetLocalDisplayIndex refused: %d is not between 1 and %d."), DisplayIndex, UWB_LocalPlayersSubsystem::MaxLocalSlots);
		return;
	}
	if (AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestSetLocalDisplayIndex")))
	{
		PlayerState->SetLocalDisplayIndex(DisplayIndex);
	}
}

void UWB_PlayerRequestComponent::ServerEnterStation_Implementation(AWB_HubStation_Base* Station)
{
	if (!Station)
	{
		UE_LOG(LogWBPlayerRequests, Warning, TEXT("RequestEnterStation refused: no station."));
		return;
	}
	Station->TryEnter(GetPlayerController());
}

void UWB_PlayerRequestComponent::ServerLeaveStation_Implementation()
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestLeaveStation"));
	if (AWB_HubStation_Base* Station = AWB_HubStation_Base::FindStationOf(this, PlayerState))
	{
		Station->Leave(PlayerState);
	}
}

void UWB_PlayerRequestComponent::ServerStationAction_Implementation(FGameplayTag Action)
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestStationAction"));
	AWB_HubStation_Base* Station = AWB_HubStation_Base::FindStationOf(this, PlayerState);
	if (!Station)
	{
		UE_LOG(LogWBPlayerRequests, Warning, TEXT("RequestStationAction refused: %s uses no station."), *GetNameSafe(PlayerState));
		return;
	}
	Station->HandleStationAction(PlayerState, Action);
}

UWB_LaunchFlowComponent* UWB_PlayerRequestComponent::GetServerLaunchFlow(const TCHAR* Request) const
{
	UWB_LaunchFlowComponent* LaunchFlow = UWB_LaunchFlowComponent::GetLaunchFlow(this);
	if (!LaunchFlow)
	{
		UE_LOG(LogWBPlayerRequests, Warning, TEXT("%s refused: no match launch outside the hub."), Request);
	}
	return LaunchFlow;
}

void UWB_PlayerRequestComponent::ServerProposeMatch_Implementation()
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestProposeMatch"));
	UWB_LaunchFlowComponent* LaunchFlow = GetServerLaunchFlow(TEXT("RequestProposeMatch"));
	if (PlayerState && LaunchFlow)
	{
		LaunchFlow->ProposeMatch(PlayerState);
	}
}

void UWB_PlayerRequestComponent::ServerLaunchVote_Implementation(bool bAccept)
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestLaunchVote"));
	UWB_LaunchFlowComponent* LaunchFlow = GetServerLaunchFlow(TEXT("RequestLaunchVote"));
	if (PlayerState && LaunchFlow)
	{
		LaunchFlow->SubmitVote(PlayerState, bAccept);
	}
}

void UWB_PlayerRequestComponent::ServerMoveTeam_Implementation(int32 Direction)
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestMoveTeam"));
	UWB_LaunchFlowComponent* LaunchFlow = GetServerLaunchFlow(TEXT("RequestMoveTeam"));
	if (PlayerState && LaunchFlow)
	{
		LaunchFlow->MoveTeam(PlayerState, Direction);
	}
}

void UWB_PlayerRequestComponent::ServerCycleTeamColor_Implementation(int32 Direction)
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestCycleTeamColor"));
	UWB_LaunchFlowComponent* LaunchFlow = GetServerLaunchFlow(TEXT("RequestCycleTeamColor"));
	if (PlayerState && LaunchFlow)
	{
		LaunchFlow->CycleTeamColor(PlayerState, Direction);
	}
}

void UWB_PlayerRequestComponent::ServerCycleMap_Implementation(int32 Direction)
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestCycleMap"));
	UWB_LaunchFlowComponent* LaunchFlow = GetServerLaunchFlow(TEXT("RequestCycleMap"));
	if (PlayerState && LaunchFlow)
	{
		LaunchFlow->CycleMap(PlayerState, Direction);
	}
}

void UWB_PlayerRequestComponent::ServerSetLaunchReady_Implementation(bool bReady)
{
	AWB_PlayerState* PlayerState = GetServerPlayerState(TEXT("RequestSetLaunchReady"));
	UWB_LaunchFlowComponent* LaunchFlow = GetServerLaunchFlow(TEXT("RequestSetLaunchReady"));
	if (PlayerState && LaunchFlow)
	{
		LaunchFlow->SetReady(PlayerState, bReady);
	}
}

#include "Hub/WB_HubGameState.h"

#include "Engine/GameInstance.h"
#include "GameFramework/PlayerState.h"
#include "Hub/Launch/WB_LaunchFlowComponent.h"
#include "Net/UnrealNetwork.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/WB_SessionTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBHub, Log, All);

AWB_HubGameState::AWB_HubGameState()
{
	HubPhase = WBTags::Hub_Phase_Free;
	LaunchFlow = CreateDefaultSubobject<UWB_LaunchFlowComponent>(TEXT("LaunchFlow"));
}

void AWB_HubGameState::BeginPlay()
{
	Super::BeginPlay();
	const UGameInstance* GameInstance = GetGameInstance();
	if (UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr)
	{
		// No "new gamepad" request during the welcome screen: the first gamepad that presses is P1's. None during a launch either (HM-24).
		LocalPlayers->SetJoinRequestsEnabled(HubPhase == WBTags::Hub_Phase_Free);
	}
}

void AWB_HubGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr)
	{
		LocalPlayers->SetJoinRequestsEnabled(false);
	}
	Super::EndPlay(EndPlayReason);
}

void AWB_HubGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWB_HubGameState, HubPhase);
}

void AWB_HubGameState::SetHubPhase(FGameplayTag NewPhase)
{
	if (NewPhase == HubPhase)
	{
		return;
	}
	HubPhase = NewPhase;
	OnRep_HubPhase();
}

void AWB_HubGameState::OnRep_HubPhase()
{
	const UGameInstance* GameInstance = GetGameInstance();
	UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	if (LocalPlayers && HasActorBegunPlay())
	{
		LocalPlayers->SetJoinRequestsEnabled(HubPhase == WBTags::Hub_Phase_Free);
	}
	OnHubPhaseChanged.Broadcast(HubPhase);
}

void AWB_HubGameState::MulticastPlayerAnnounced_Implementation(APlayerState* ArrivingPlayer)
{
	UE_LOG(LogWBHub, Display, TEXT("Ding dong! %s rings at the front door."), *GetNameSafe(ArrivingPlayer));
	OnPlayerAnnounced.Broadcast(ArrivingPlayer);
}

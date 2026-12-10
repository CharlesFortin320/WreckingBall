#include "Hub/WB_HubGameState.h"

#include "Net/UnrealNetwork.h"
#include "Session/WB_SessionTags.h"

AWB_HubGameState::AWB_HubGameState()
{
	HubPhase = WBTags::Hub_Phase_Free;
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
	OnHubPhaseChanged.Broadcast(HubPhase);
}

#include "Session/WB_GameState_Base.h"

#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

void AWB_GameState_Base::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWB_GameState_Base, bJoinLocked);
}

void AWB_GameState_Base::SetJoinLocked(bool bLocked)
{
	if (bLocked == bJoinLocked)
	{
		return;
	}
	bJoinLocked = bLocked;
	OnRep_JoinLocked();
}

void AWB_GameState_Base::OnRep_JoinLocked()
{
	OnJoinLockChanged.Broadcast(bJoinLocked);
}

int32 AWB_GameState_Base::GetHumanCount() const
{
	int32 Count = 0;
	for (const APlayerState* PlayerState : PlayerArray)
	{
		Count += PlayerState && !PlayerState->IsABot() && !PlayerState->IsInactive() ? 1 : 0;
	}
	return Count;
}

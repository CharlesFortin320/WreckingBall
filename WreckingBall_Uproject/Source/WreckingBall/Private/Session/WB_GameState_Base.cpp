#include "Session/WB_GameState_Base.h"

#include "GameFramework/PlayerState.h"
#include "Match/WB_TeamLibrary.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBSessionState, Log, All);

void AWB_GameState_Base::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWB_GameState_Base, bJoinLocked);
	DOREPLIFETIME(AWB_GameState_Base, TeamColors);
	DOREPLIFETIME(AWB_GameState_Base, bAllPlayersLoaded);
}

void AWB_GameState_Base::SetAllPlayersLoaded(bool bLoaded)
{
	if (bLoaded == bAllPlayersLoaded)
	{
		return;
	}
	bAllPlayersLoaded = bLoaded;
	OnRep_AllPlayersLoaded();
}

void AWB_GameState_Base::OnRep_AllPlayersLoaded()
{
	UE_LOG(LogWBSessionState, Log, TEXT("All players loaded: %s."), bAllPlayersLoaded ? TEXT("yes") : TEXT("waiting"));
	if (bAllPlayersLoaded)
	{
		OnAllPlayersLoaded.Broadcast();
	}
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

void AWB_GameState_Base::SetTeamColors(const TArray<int32>& NewColors)
{
	if (NewColors == TeamColors)
	{
		return;
	}
	if (!NewColors.IsEmpty())
	{
		const UWB_TeamDefinitionData* Definitions = UWB_TeamLibrary::GetTeamDefinitions();
		if (!Definitions)
		{
			return;
		}
		if (NewColors.Num() != 2 || NewColors[0] == NewColors[1] || !Definitions->ChoosableTeams.IsValidIndex(NewColors[0]) || !Definitions->ChoosableTeams.IsValidIndex(NewColors[1]))
		{
			UE_LOG(LogWBSessionState, Warning, TEXT("SetTeamColors refused: two different indices of Choosable Teams expected in %s."), *Definitions->GetName());
			return;
		}
	}
	TeamColors = NewColors;
	OnRep_TeamColors();
}

void AWB_GameState_Base::OnRep_TeamColors()
{
	OnTeamColorsChanged.Broadcast();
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

#include "Session/WB_PlayerController.h"

#include "Camera/Hub/WB_HubLeashComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Hub/WB_HubGameMode.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/WB_GameMode_Base.h"
#include "Session/WB_PlayerRequestComponent.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionRulesData.h"
#include "Session/WB_SessionTags.h"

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

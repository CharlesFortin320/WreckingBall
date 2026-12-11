#include "Session/WB_PlayerController.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Session/WB_GameMode_Base.h"

bool AWB_PlayerController::PressSwitchOrPass()
{
	if (UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this))
	{
		return Roster->SwitchOrPass(this);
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

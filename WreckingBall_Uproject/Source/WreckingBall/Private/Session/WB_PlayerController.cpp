#include "Session/WB_PlayerController.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Session/WB_GameMode_Base.h"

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

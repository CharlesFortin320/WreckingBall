#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "WB_PlayerController.generated.h"

/**
 * Base PlayerController of the project (hub foundations, lot 4): parent of BP_TP_SoccerPlayerController.
 * When the player leaves (local player removed or network disconnection), it lets the GameMode keep the pawn for a departure
 * (AWB_GameMode_Base::HandlePawnLeaving: the hub fades it out). Without a GameMode that takes it, the engine behavior is unchanged.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_PlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void Destroyed() override;
};

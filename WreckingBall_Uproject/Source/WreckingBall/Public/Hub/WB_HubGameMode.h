#pragma once

#include "CoreMinimal.h"
#include "Session/WB_GameMode_Base.h"
#include "WB_HubGameMode.generated.h"

class AWB_HubGameState;

/**
 * GameMode of the hub, the house (devis fondations-hub): base of BP_HubGameMode. Uses AWB_HubGameState.
 * The arrival through the front door, the departure fade (lot 4) and the travel to a match (lot 6) are added by the later lots.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_HubGameMode : public AWB_GameMode_Base
{
	GENERATED_BODY()

public:
	AWB_HubGameMode();

	/** The GameState of the hub. None when the GameState Class is not an AWB_HubGameState. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	AWB_HubGameState* GetHubGameState() const;
};

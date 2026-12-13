#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "WB_HubWelcomeCamera.generated.h"

/**
 * View of the welcome screen (devis main-menu-hub, lot A): the living room, before P1 presses Start.
 * While the hub is in Hub.Phase.Welcome, AWB_HubGameMode makes it the view of P1. One per hub map; place it like any camera.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_HubWelcomeCamera : public ACameraActor
{
	GENERATED_BODY()

public:
	/** The welcome camera of the map of WorldContextObject (the first one found). None when the map has none. */
	UFUNCTION(BlueprintPure, Category = "Hub|Welcome", meta = (WorldContext = "WorldContextObject"))
	static AWB_HubWelcomeCamera* FindWelcomeCamera(const UObject* WorldContextObject);
};

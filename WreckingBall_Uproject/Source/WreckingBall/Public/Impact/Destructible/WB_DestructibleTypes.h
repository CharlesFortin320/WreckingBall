#pragma once

#include "CoreMinimal.h"
#include "WB_DestructibleTypes.generated.h"

/** State of a destructible (devis nettoyage-doublons, lot D3). Replaces the Blueprint enum E_DestructibleState. */
UENUM(BlueprintType, meta = (DisplayName = "WB Destructible State"))
enum class EWB_DestructibleState : uint8
{
	/** Not damaged yet. */
	Intact,
	/** Took damage, still standing. */
	Damaged,
	/** Broken: health at zero. */
	Destroyed
};

/** Side of a wall (devis nettoyage-doublons, lot D3). Replaces the Blueprint enum E_Wallside. Side A faces the actor +Y, side B the actor -Y. */
UENUM(BlueprintType, meta = (DisplayName = "WB Wall Side"))
enum class EWB_WallSide : uint8
{
	/** No side: edge hit. */
	None,
	/** Side facing the actor +Y. */
	SideA UMETA(DisplayName = "Side A"),
	/** Side facing the actor -Y. */
	SideB UMETA(DisplayName = "Side B")
};

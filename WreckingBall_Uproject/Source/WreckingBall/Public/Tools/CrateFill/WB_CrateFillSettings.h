#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_CrateFillSettings.generated.h"

/**
 * Settings of a filled crate (devis remplissage-caisses): how many free physics objects it may hold, and when its static bed disappears.
 * Shared by the crates of the same behavior (DA_CrateFillSettings_*). The free object cap is used by the generator (lot 2); the tip angle and
 * the impact threshold by the crate in game (lot 4).
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design"))
class WRECKINGBALL_API UWB_CrateFillSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Largest number of free physics objects on the bed of one crate. A recipe asking for more is capped, with a warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill", meta = (ClampMin = "0"))
	int32 MaxFreeObjects = 16;

	/** Tilt of the crate from its placed pose, in degrees, past which the bed and its collision disappear and the free objects fall (lot 4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float TipAngle = 35.f;

	/** Impulse of a hit on the crate (kg x cm/s, the impulse unit of Unreal) above which the bed and its collision disappear (lot 4). Lighter hits only move the free objects. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill", meta = (ClampMin = "0"))
	float ImpactThreshold = 5000.f;

	/** Time in seconds the objects of the bed take to shrink to nothing once the bed is released, like the debris. Its collision goes at once, so the free objects fall. 0 = the bed disappears at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill", meta = (ClampMin = "0", Units = "s"))
	float BedShrinkDuration = 0.4f;
};

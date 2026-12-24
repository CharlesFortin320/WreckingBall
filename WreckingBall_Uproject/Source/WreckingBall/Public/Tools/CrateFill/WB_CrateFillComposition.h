#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tools/CrateFill/WB_CrateFillTypes.h"
#include "WB_CrateFillComposition.generated.h"

class UWB_CrateFillRecipe;
class UWB_CrateFillSettings;
class UWB_CrateProfile;

/**
 * Saved crate fill (devis remplissage-caisses, lot 3): the static bed, its collision and the exact poses of the free layer, kept from a preview
 * of the generator (WB Tools > Content > Crate Profile, Composition section). Loading it gives back the saved poses, without generating again.
 * The placements are in the frame of the crate profile, which is the frame of the Crate Fill component of the crate. Written by the tool only.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design"))
class WRECKINGBALL_API UWB_CrateFillComposition : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Height of the bed above the floor (cm). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bed")
	float BedHeight = 0.f;

	/** Static instances of the bed: mesh and transform of each product, in the frame of the crate profile. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bed")
	TArray<FWB_CrateFillPlacement> Bed;

	/** The eight corners of the bed collision (floor corners, then top corners), in the frame of the crate profile. Empty when there is no bed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bed")
	TArray<FVector> BedCollisionCorners;

	/** Free physics objects: class and exact pose of each one, in the frame of the crate profile, in the order they were placed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Free Layer")
	TArray<FWB_CrateFillPlacement> FreeObjects;

#if WITH_EDITORONLY_DATA
	/** Crate profile the composition was made for. A crate with another profile cannot use it. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	TSoftObjectPtr<UWB_CrateProfile> Profile;

	/** Revision of the crate profile when the composition was saved. Another revision asks for a new validation before it is assigned. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	int32 ProfileRevision = 0;

	/** Recipe used: Regenerate in the panel starts from it, with the seed below. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	TSoftObjectPtr<UWB_CrateFillRecipe> Recipe;

	/** Crate fill settings used (cap of free objects). */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	TSoftObjectPtr<UWB_CrateFillSettings> Settings;

	/** Seed used. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	int32 Seed = 0;

	/** Version of the generator that made the composition. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	int32 GeneratorVersion = 0;

	/** Free objects asked by the recipe when the composition was made (lot 4 report). -1 for a composition saved before lot 4: overwrite it to know. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	int32 FreeRequested = -1;

	/** Free objects aimed for: the request capped by Max Free Objects of the crate fill settings. -1 for a composition saved before lot 4. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	int32 FreeTarget = -1;

	/** Refused tries of the free layer, by cause, when the composition was made. */
	UPROPERTY(VisibleAnywhere, Category = "Origin")
	TArray<FString> RefusalCauses;
#endif
};

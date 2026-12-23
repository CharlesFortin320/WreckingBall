#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Tools/CrateFill/WB_CrateFillTypes.h"
#include "WB_CrateFillRecipe.generated.h"

/**
 * Recipe of a crate fill (devis remplissage-caisses, lot 2): the products drawn, their orientation, the seed, the static bed and the free layer.
 * The generator (WB Tools > Content > Crate Profile, Generator section) uses it with the crate profile to build a fill. One recipe can fill
 * several crate models; change the seed to try another arrangement.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design"))
class WRECKINGBALL_API UWB_CrateFillRecipe : public UDataAsset
{
	GENERATED_BODY()

public:
	// ---- Products ----

	/** Products drawn, with their relative weights. Used by the free layer, and by the bed when Bed Products is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Products")
	TArray<FWB_CrateFillEntry> Products;

	/** Largest random turn of a product around the floor normal, each way, in degrees. 180 = any heading. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Products", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float YawRange = 180.f;

	/** Largest random tilt of a product away from its upright pose, in degrees. 0 = always upright. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Products", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float TiltRange = 20.f;

	/** Seed of the draw: the same profile, recipe and seed give the same fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Products")
	int32 Seed = 1;

	// ---- Bed ----

	/** Height of the static bed above the crate floor (cm). Its simple collision stops there; it is capped by the maximum fill height of the profile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bed", meta = (ClampMin = "0", Units = "Centimeters"))
	float BedHeight = 35.f;

	/** How close the bed products are: 1 = centers one product size apart, above 1 = tighter (they overlap, which is fine since they never move). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bed", meta = (ClampMin = "0.5", ClampMax = "3"))
	float BedDensity = 1.2f;

	/** Random shift of each bed product from its grid point, as a fraction of the spacing. Higher looks less regular. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bed", meta = (ClampMin = "0", ClampMax = "1"))
	float BedJitter = 0.35f;

	/** How far the bed products may stick out above the bed height (cm), for a natural surface. Free products may sink into them by as much. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bed", meta = (ClampMin = "0", Units = "Centimeters"))
	float BedRelief = 3.f;

	/** Number of product layers kept from the top of the bed. 0 keeps every layer; fewer layers cost fewer instances (the lower ones are hidden under the top ones). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bed", meta = (ClampMin = "0"))
	int32 BedVisibleLayers = 2;

	/** Products of the bed, with their weights. Empty uses Products. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bed")
	TArray<FWB_CrateFillEntry> BedProducts;

	// ---- Free layer ----

	/** Number of free physics objects wanted on the bed. Capped by Max Free Objects of the crate fill settings, with a warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Layer", meta = (ClampMin = "0"))
	int32 FreeObjectCount = 12;

	/** How high a free object may rest on other free objects: largest height of its bottom above the bed (cm). 0 = only on the bed. Lower avoids objects perched on one contact. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Layer", meta = (ClampMin = "0", Units = "Centimeters"))
	float FreeStackHeight = 8.f;

	/** Products of the bed: Bed Products, or Products when it is empty. */
	const TArray<FWB_CrateFillEntry>& GetBedProducts() const { return BedProducts.IsEmpty() ? Products : BedProducts; }
};

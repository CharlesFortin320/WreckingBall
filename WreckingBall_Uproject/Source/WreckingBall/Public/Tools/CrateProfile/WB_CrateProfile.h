#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_CrateProfile.generated.h"

/**
 * Inner volume of a crate model (devis remplissage-caisses, lot 1), shared by every crate Blueprint of the same geometry.
 * The points are in the frame of the crate's UWB_CrateProfileComponent. The allowed volume is the convex hull of the eight corners.
 * Edit the corners with the handles of the component in the crate Blueprint viewport, or in WB Tools > Content > Crate Profile.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design"))
class WRECKINGBALL_API UWB_CrateProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Four inner floor corners, counterclockwise seen from the rim, in the frame of the crate profile component (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, EditFixedSize, Category = "Crate Profile")
	TArray<FVector> FloorCorners = {FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector};

	/** Four inner rim corners in the same order, each one above its matching floor corner (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, EditFixedSize, Category = "Crate Profile")
	TArray<FVector> RimCorners = {FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector};

	/** Clearance kept from the inside of the walls by the fill, in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Profile", meta = (ClampMin = "0", Units = "Centimeters"))
	float WallMargin = 0.f;

	/** Maximum height of the fill above the floor, measured along the floor normal. It may go past the rim to form a mound. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Profile", meta = (ClampMin = "0", Units = "Centimeters"))
	float MaxFillHeight = 0.f;

	/** Fingerprint of the corners and settings: a saved composition made with another value needs to be validated again. */
	UFUNCTION(BlueprintPure, Category = "Crate Profile")
	int32 GetProfileRevision() const;
};

#pragma once

#include "CoreMinimal.h"
#include "Impact/Profile/WB_DestructibleProfile_Base.h"
#include "WB_DestructibleColumnProfile.generated.h"

class UGeometryCollection;
class UStaticMesh;
class UMaterialInterface;

/**
 * Profile of a destructible column: breakable cover around an unbreakable beam (devis nettoyage-doublons, lot D1).
 * Parent of the Blueprint PDA_DestructibleColumnProfile; same property names as its old Blueprint variables.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Destruction"))
class WRECKINGBALL_API UWB_DestructibleColumnProfile : public UWB_DestructibleProfile_Base
{
	GENERATED_BODY()

public:
	/** Geometry Collection of the breakable cover around the beam. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	TObjectPtr<UGeometryCollection> CoverGeometryCollection;

	/** Static mesh of the beam. It never breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	TObjectPtr<UStaticMesh> BeamMesh;

	/** Radial impulse (velocity change, cm/s) applied to the cover pieces when the column is destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	double CollapseImpulseStrength = 150.0;

	/** Radius in cm of the collapse impulse, from the Blocker center. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	double CollapseImpulseRadius = 300.0;

	/** Seconds before the debris is hidden when the level has no physics budget manager. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	double DebrisLifetime = 8.0;

	/** If true, the Blocker stops colliding when the column is destroyed; the beam keeps its own collision. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column")
	bool DisableBlockerOnDestroyed = true;

	/** Materials for the cover: entry i goes to slot i, an empty entry keeps the original material. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column|Materials")
	TArray<TObjectPtr<UMaterialInterface>> CoverMaterials;

	/** Materials for the beam: entry i goes to slot i, an empty entry keeps the original material. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Column|Materials")
	TArray<TObjectPtr<UMaterialInterface>> BeamMaterials;
};

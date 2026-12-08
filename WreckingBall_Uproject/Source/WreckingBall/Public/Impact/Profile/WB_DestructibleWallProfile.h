#pragma once

#include "CoreMinimal.h"
#include "Impact/Profile/WB_DestructibleProfile_Base.h"
#include "WB_DestructibleWallProfile.generated.h"

class UMaterialInterface;
class USoundBase;
class UNiagaraSystem;
class UPhysicalMaterial;

/**
 * Profile of a destructible wall: debris, cracks, collapse fields and feedback, breakable sides (devis nettoyage-doublons, lot D1).
 * Parent of the Blueprint PDA_DestructibleWallProfile; same property names as its old Blueprint variables.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Destruction"))
class WRECKINGBALL_API UWB_DestructibleWallProfile : public UWB_DestructibleProfile_Base
{
	GENERATED_BODY()

public:
	/** Seconds before resting debris are removed after the collapse; both Geometry Collections are hidden shortly after as a safety net. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	double DebrisLifetime = 8.0;

	/** If true, the Blocker is disabled when the wall is Destroyed so the ball can go through. False for walls with a brick side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	bool DisableBlockerOnDestroyed = true;

	/** Decal material placed at the impact point on each damaging hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	TObjectPtr<UMaterialInterface> CrackDecalMaterial;

	/** Strain of the small field applied to the hit side on each damaging hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	double LocalFieldStrain = 0.0;

	/** Strain of the field covering both plaster sides on collapse; it must break every cluster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	double TotalFieldStrain = 0.0;

	/** Sound played once when the wall collapses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	TObjectPtr<USoundBase> CollapseSound;

	/** Niagara system played once when the wall collapses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	TObjectPtr<UNiagaraSystem> CollapseFX;

	/** Radius in cm of the impulse applied to the debris when the wall collapses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall")
	double CollapseImpulseRadius = 600.0;

	/** If false, side A takes no damage and never collapses (e.g. exterior brick). The middle layer never breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall|Layers")
	bool SideADestructible = true;

	/** If false, side B takes no damage and never collapses (e.g. exterior brick). The middle layer never breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall|Layers")
	bool SideBDestructible = true;

	/** Physical material whose surface type is used for impact feedback on side A (actor +Y). Empty: the profile SurfaceType. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall|Feedback")
	TObjectPtr<UPhysicalMaterial> SideAPhysicalMaterial;

	/** Physical material whose surface type is used for impact feedback on side B (actor -Y). Empty: the profile SurfaceType. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall|Feedback")
	TObjectPtr<UPhysicalMaterial> SideBPhysicalMaterial;
};

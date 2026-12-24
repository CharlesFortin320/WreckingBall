#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "WB_CrateBedCollisionComponent.generated.h"

class UBodySetup;

/**
 * Collision of the bed of a crate fill (devis remplissage-caisses, lot 4): one convex shape, the volume of the crate profile cut at the bed
 * height, built in game from the eight corners saved in the composition. It is welded to the physics body of the crate and adds no mass to it.
 * Built and removed by the Crate Fill component only; it draws nothing.
 */
UCLASS(ClassGroup = (WreckingBall), NotBlueprintable, meta = (DisplayName = "Crate Bed Collision"))
class WRECKINGBALL_API UWB_CrateBedCollisionComponent : public UPrimitiveComponent
{
	GENERATED_BODY()

public:
	UWB_CrateBedCollisionComponent();

	/** Builds the convex shape from points in the frame of this component. Call it before the component is registered. False when the shape is flat. */
	bool SetCorners(const TArray<FVector>& Corners);

	virtual UBodySetup* GetBodySetup() override { return BodySetup; }
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;

private:
	/** Shape built in game, never saved. */
	UPROPERTY(Transient)
	TObjectPtr<UBodySetup> BodySetup;

	/** Box of the corners, in the frame of this component. */
	FBox LocalBox = FBox(ForceInit);
};

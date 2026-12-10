#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WB_HubEntryPoint.generated.h"

class UArrowComponent;
class UBillboardComponent;

/**
 * Front door of the hub (hub foundations, lot 4): placed outside, in front of the door. A player who arrives (any player but P1 of the host)
 * appears here, faces ArrivalPoint, then enters with a forced Dash toward it. One per hub map.
 * Editor preview: the arrow shows the Dash direction; drag the ArrivalPoint diamond to the spot inside the house.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_HubEntryPoint : public AActor
{
	GENERATED_BODY()

public:
	AWB_HubEntryPoint();

	/** Spot inside the house the arrival Dash heads to, relative to this actor (drag the diamond in the viewport). Place it about one Dash away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub|Entry", meta = (MakeEditWidget = "true"))
	FVector ArrivalPoint = FVector(400.f, 0.f, 0.f);

	/** World location of ArrivalPoint. */
	UFUNCTION(BlueprintPure, Category = "Hub|Entry")
	FVector GetArrivalLocation() const;

	/** Rotation (yaw only) that faces ArrivalPoint from this entry point: the direction of the arrival Dash. */
	UFUNCTION(BlueprintPure, Category = "Hub|Entry")
	FRotator GetEntryRotation() const;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Hub|Entry")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Editor preview of the Dash direction (points to ArrivalPoint). */
	UPROPERTY(VisibleAnywhere, Category = "Hub|Entry")
	TObjectPtr<UArrowComponent> DashArrow;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif
};

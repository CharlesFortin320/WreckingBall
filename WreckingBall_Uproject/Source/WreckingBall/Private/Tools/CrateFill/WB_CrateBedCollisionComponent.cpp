#include "Tools/CrateFill/WB_CrateBedCollisionComponent.h"

#include "PhysicsEngine/BodySetup.h"

UWB_CrateBedCollisionComponent::UWB_CrateBedCollisionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetMobility(EComponentMobility::Movable);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	bHiddenInGame = true;
	// Welded to the body of the crate when it simulates physics.
	BodyInstance.bAutoWeld = true;
}

bool UWB_CrateBedCollisionComponent::SetCorners(const TArray<FVector>& Corners)
{
	LocalBox = FBox(Corners);
	// Technical guard: a flat or empty set of points cannot make a convex shape.
	if (Corners.Num() < 4 || !LocalBox.IsValid || LocalBox.GetSize().GetMin() < UE_KINDA_SMALL_NUMBER)
	{
		BodySetup = nullptr;
		return false;
	}

	BodySetup = NewObject<UBodySetup>(this, NAME_None, RF_Transient);
	BodySetup->BodySetupGuid = FGuid::NewGuid();
	BodySetup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	BodySetup->bGenerateMirroredCollision = false;
	FKConvexElem Shape;
	Shape.VertexData = Corners;
	Shape.UpdateElemBox();
	// The bed must not make the crate heavier: its volume is close to the volume of the crate.
	Shape.SetContributeToMass(false);
	BodySetup->AggGeom.ConvexElems.Add(Shape);
	// In a game world the shape is cooked at runtime.
	BodySetup->CreatePhysicsMeshes();
	return true;
}

FBoxSphereBounds UWB_CrateBedCollisionComponent::CalcBounds(const FTransform& LocalToWorld) const
{
	return LocalBox.IsValid ? FBoxSphereBounds(LocalBox.TransformBy(LocalToWorld)) : Super::CalcBounds(LocalToWorld);
}

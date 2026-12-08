#include "Match/WB_TeamZoneComponent.h"


UWB_TeamZoneComponent::UWB_TeamZoneComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	CanCharacterStepUpOn = ECB_No;
	bHiddenInGame = true;
	InitBoxExtent(FVector(1000.f, 1000.f, 200.f));
}

bool UWB_TeamZoneComponent::IsLocationInside(FVector Location, float Margin) const
{
	const FVector Local = GetComponentTransform().InverseTransformPositionNoScale(Location);
	const FVector Extent = GetScaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X + Margin && FMath::Abs(Local.Y) <= Extent.Y + Margin;
}

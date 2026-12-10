#include "Hub/WB_HubEntryPoint.h"

#include "Components/ArrowComponent.h"
#include "Components/BillboardComponent.h"

AWB_HubEntryPoint::AWB_HubEntryPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	DashArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("DashArrow"));
	DashArrow->SetupAttachment(SceneRoot);
	DashArrow->SetHiddenInGame(true);
	DashArrow->bIsScreenSizeScaled = false;

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(SceneRoot);
		Sprite->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	}
#endif
}

FVector AWB_HubEntryPoint::GetArrivalLocation() const
{
	return GetActorTransform().TransformPosition(ArrivalPoint);
}

FRotator AWB_HubEntryPoint::GetEntryRotation() const
{
	const FVector Direction = (GetArrivalLocation() - GetActorLocation()).GetSafeNormal2D();
	return Direction.IsNearlyZero() ? FRotator(0.f, GetActorRotation().Yaw, 0.f) : FRotator(0.f, Direction.Rotation().Yaw, 0.f);
}

void AWB_HubEntryPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (DashArrow)
	{
		// The arrow goes from the entry point to ArrivalPoint, as long as the way in.
		DashArrow->SetWorldRotation(GetEntryRotation());
		DashArrow->ArrowLength = FMath::Max(ArrivalPoint.Size2D(), 1.f);
		DashArrow->MarkRenderStateDirty();
	}
}

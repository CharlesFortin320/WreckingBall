#include "Environment/WB_FurnitureFillComponent.h"

#include "CollisionShape.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Misc/ScopeExit.h"
#include "PhysicsEngine/BodySetup.h"

DEFINE_LOG_CATEGORY_STATIC(LogFurnitureFill, Log, All);

namespace
{
const UStaticMeshComponent* FindProductMesh(const TSubclassOf<AActor> Product)
{
	if (!Product)
	{
		return nullptr;
	}

	const AActor* Defaults = Product->GetDefaultObject<AActor>();
	if (const UStaticMeshComponent* NativeMesh = Defaults->FindComponentByClass<UStaticMeshComponent>())
	{
		return NativeMesh->GetStaticMesh() ? NativeMesh : nullptr;
	}

	UBlueprintGeneratedClass* BlueprintClass = Cast<UBlueprintGeneratedClass>(Product.Get());
	TArray<const UBlueprintGeneratedClass*> Hierarchy;
	UBlueprintGeneratedClass::GetGeneratedClassesHierarchy(Product.Get(), Hierarchy);
	for (const UBlueprintGeneratedClass* Class : Hierarchy)
	{
		if (!Class->SimpleConstructionScript)
		{
			continue;
		}

		for (USCS_Node* Node : Class->SimpleConstructionScript->GetAllNodes())
		{
			const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Node->GetActualComponentTemplate(BlueprintClass));
			if (Mesh && Mesh->GetStaticMesh() && Mesh->GetRelativeTransform().Equals(FTransform::Identity))
			{
				return Mesh;
			}
		}
	}
	return nullptr;
}

const UBodySetup* FindSimpleCollision(const UStaticMeshComponent* Mesh)
{
	const UBodySetup* Body = Mesh && Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetBodySetup() : nullptr;
	return Body && Body->AggGeom.GetElementCount() > 0
		&& Body->GetCollisionTraceFlag() != CTF_UseComplexAsSimple ? Body : nullptr;
}

constexpr float ContactTolerance = 0.25f;
}

void UWB_FurnitureFillComponent::FindSupports(TArray<UPrimitiveComponent*>& OutSupports) const
{
	AActor* Owner = GetOwner();
	if (SupportComponents.IsEmpty())
	{
		if (UStaticMeshComponent* Root = Cast<UStaticMeshComponent>(Owner->GetRootComponent()); Root && Root->IsQueryCollisionEnabled())
		{
			OutSupports.Add(Root);
		}
		return;
	}

	for (const FComponentReference& Reference : SupportComponents)
	{
		UPrimitiveComponent* Support = Cast<UPrimitiveComponent>(Reference.GetComponent(Owner));
		if (Support && Support->GetOwner() == Owner && Support->IsQueryCollisionEnabled())
		{
			OutSupports.AddUnique(Support);
		}
	}
}

bool UWB_FurnitureFillComponent::ValidatePlacement(const FWB_FurniturePlacement& Placement,
	const TArray<UPrimitiveComponent*>& Supports, const TArray<FWB_FurniturePlacement>& Occupied) const
{
	if (!Rows.IsValidIndex(Placement.RowIndex))
	{
		return false;
	}

	const UStaticMeshComponent* ProductMesh = FindProductMesh(Placement.Product);
	const UBodySetup* Body = FindSimpleCollision(ProductMesh);
	if (!Body)
	{
		return false;
	}

	const FTransform& OwnerTransform = GetOwner()->GetActorTransform();
	const FTransform ProductWorld = Placement.LocalTransform * OwnerTransform;
	const FBox LocalBox = Body->AggGeom.CalcAABB(FTransform::Identity);
	const FVector Extent = LocalBox.GetExtent();
	const FVector Base(LocalBox.GetCenter().X, LocalBox.GetCenter().Y, LocalBox.Min.Z);
	const FVector Footprint[] = {
		FVector::ZeroVector,
		FVector(Extent.X, Extent.Y, 0.0), FVector(Extent.X, -Extent.Y, 0.0),
		FVector(-Extent.X, Extent.Y, 0.0), FVector(-Extent.X, -Extent.Y, 0.0)
	};

	const FCollisionQueryParams Query(SCENE_QUERY_STAT(FurnitureFill), false);
	const FVector ContactOffset = OwnerTransform.TransformVector(FVector::UpVector * ContactTolerance);
	for (const FVector& Offset : Footprint)
	{
		const FVector Point = ProductWorld.TransformPosition(Base + Offset);
		bool bSupported = false;
		for (UPrimitiveComponent* Support : Supports)
		{
			FHitResult Hit;
			if (Support->LineTraceComponent(Hit, Point, Point - ContactOffset * 2.0, Query))
			{
				bSupported = true;
				break;
			}
		}
		if (!bSupported)
		{
			UE_LOG(LogFurnitureFill, VeryVerbose, TEXT("Product footprint has no collision support at %s."), *Point.ToString());
			return false;
		}
	}

	// A query-only copy supplies the complete simple collision without constructing the product actor.
	UStaticMeshComponent* Probe = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Probe->SetStaticMesh(ProductMesh->GetStaticMesh());
	Probe->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Probe->SetGenerateOverlapEvents(false);
	Probe->SetWorldTransform(ProductWorld);
	Probe->RegisterComponentWithWorld(GetWorld());
	ON_SCOPE_EXIT { Probe->DestroyComponent(); };

	if (!Probe->GetBodyInstance()->IsValidBodyInstance())
	{
		UE_LOG(LogFurnitureFill, VeryVerbose, TEXT("Could not register collision probe for %s."), *GetNameSafe(Placement.Product.Get()));
		return false;
	}

	for (UPrimitiveComponent* Support : Supports)
	{
		if (Support->ComponentOverlapComponent(Probe, ProductWorld.GetLocation(), ProductWorld.GetRotation(), Query))
		{
			UE_LOG(LogFurnitureFill, VeryVerbose, TEXT("Product penetrates support %s."), *GetNameSafe(Support));
			return false;
		}
	}

	const double Margin = FMath::Max(0.0f, Clearance);
	const FBox Bounds = Body->AggGeom.CalcAABB(ProductWorld).ExpandBy(FVector(Margin, Margin, 0.0));
	for (const FWB_FurniturePlacement& Other : Occupied)
	{
		const UStaticMeshComponent* OtherMesh = FindProductMesh(Other.Product);
		const UBodySetup* OtherBody = FindSimpleCollision(OtherMesh);
		const FTransform OtherWorld = Other.LocalTransform * OwnerTransform;
		if (!OtherBody || !OtherBody->AggGeom.CalcAABB(OtherWorld).Intersect(Bounds))
		{
			continue;
		}

		UStaticMeshComponent* OtherProbe = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		OtherProbe->SetStaticMesh(OtherMesh->GetStaticMesh());
		OtherProbe->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
		OtherProbe->SetGenerateOverlapEvents(false);
		OtherProbe->SetWorldTransform(OtherWorld);
		OtherProbe->RegisterComponentWithWorld(GetWorld());
		ON_SCOPE_EXIT { OtherProbe->DestroyComponent(); };

		if (!OtherProbe->GetBodyInstance()->IsValidBodyInstance()
			|| OtherProbe->ComponentOverlapComponent(Probe, ProductWorld.GetLocation(), ProductWorld.GetRotation(), Query)
			|| (Margin > 0.0 && OtherProbe->OverlapComponent(Bounds.GetCenter(), FQuat::Identity, FCollisionShape::MakeBox(Bounds.GetExtent()))))
		{
			return false;
		}
	}
	return true;
}

void UWB_FurnitureFillComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!GetOwner()->HasAuthority())
	{
		return;
	}

	TArray<UPrimitiveComponent*> Supports;
	FindSupports(Supports);
	if (Supports.IsEmpty())
	{
		UE_LOG(LogFurnitureFill, Warning, TEXT("%s has no usable collision support for its saved products."), *GetOwner()->GetName());
		return;
	}

	if (!SupportComponents.IsEmpty())
	{
		UGeometryCollectionComponent* Collection = Cast<UGeometryCollectionComponent>(BreakableSupport.GetComponent(GetOwner()));
		if (Collection && Collection->GetOwner() == GetOwner())
		{
			Collection->SetNotifyBreaks(true);
			Collection->OnChaosBreakEvent.AddUniqueDynamic(this, &UWB_FurnitureFillComponent::OnSupportBroken);
		}
	}

	TArray<FWB_FurniturePlacement> Occupied;
	TArray<const FWB_FurniturePlacement*> ValidPlacements;
	for (const FWB_FurniturePlacement& Placement : Placements)
	{
		if (ValidatePlacement(Placement, Supports, Occupied))
		{
			Occupied.Add(Placement);
			ValidPlacements.Add(&Placement);
		}
		else
		{
			UE_LOG(LogFurnitureFill, Warning, TEXT("%s row %d rejected a saved product (%s). Regenerate the row in the editor."),
				*GetOwner()->GetName(), Placement.RowIndex + 1, *GetNameSafe(Placement.Product.Get()));
		}
	}

	const FTransform FurnitureTransform = GetOwner()->GetActorTransform();
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FWB_FurniturePlacement* Placement : ValidPlacements)
	{
		const FTransform WorldTransform = Placement->LocalTransform * FurnitureTransform;
		if (AActor* Product = GetWorld()->SpawnActor<AActor>(Placement->Product, WorldTransform, SpawnParameters))
		{
			SpawnedProducts.Add(Product);
		}
		else
		{
			UE_LOG(LogFurnitureFill, Warning, TEXT("%s could not spawn a product on row %d."),
				*GetOwner()->GetName(), Placement->RowIndex + 1);
		}
	}
}

void UWB_FurnitureFillComponent::OnSupportBroken(const FChaosBreakEvent& BreakEvent)
{
	TArray<UPrimitiveComponent*> Supports;
	FindSupports(Supports);
	for (UPrimitiveComponent* Support : Supports)
	{
		if (Support != BreakEvent.Component)
		{
			Support->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	for (const TWeakObjectPtr<AActor>& Product : SpawnedProducts)
	{
		if (AActor* Actor = Product.Get())
		{
			TInlineComponentArray<UPrimitiveComponent*> Primitives(Actor);
			for (UPrimitiveComponent* Primitive : Primitives)
			{
				Primitive->WakeAllRigidBodies();
			}
		}
	}
	SpawnedProducts.Reset();
}

void UWB_FurnitureFillComponent::Randomize()
{
#if WITH_EDITOR
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || World->IsGameWorld() || !Owner || Owner->IsTemplate())
	{
		return;
	}

	TArray<UPrimitiveComponent*> Supports;
	FindSupports(Supports);
	if (Supports.IsEmpty())
	{
		UE_LOG(LogFurnitureFill, Warning, TEXT("%s has no usable collision support."), *Owner->GetName());
		return;
	}

	TArray<FWB_FurniturePlacement> Generated;
	TArray<FString> Report;
	const FTransform FurnitureTransform = Owner->GetActorTransform();
	FRandomStream Random(FMath::Rand());
	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		const FWB_FurnitureRow& Row = Rows[RowIndex];
		const USplineComponent* Spline = Cast<USplineComponent>(Row.Spline.GetComponent(Owner));
		const double FullLength = Spline ? Spline->GetSplineLength() : FVector::Dist2D(Row.Start, Row.End);
		const double StartDistance = Spline ? FullLength * FMath::Clamp(Row.SplineStart, 0.0f, 1.0f) : 0.0;
		const double EndDistance = Spline ? FullLength * FMath::Clamp(Row.SplineEnd, 0.0f, 1.0f) : FullLength;
		const FVector StraightDirection = (Row.End - Row.Start).GetSafeNormal2D();
		TArray<TSubclassOf<AActor>> Candidates;
		for (const UWB_FurnitureProductCatalog* Catalog : Row.Catalogs)
		{
			if (Catalog)
			{
				for (const TSubclassOf<AActor> Product : Catalog->Products)
				{
					if (FindSimpleCollision(FindProductMesh(Product)))
					{
						Candidates.AddUnique(Product);
					}
				}
			}
		}

		int32 Placed = 0;
		int32 Contacts = 0;
		constexpr int32 AttemptsPerProduct = 48;
		for (int32 Attempt = 0; Placed < Row.Quantity && !Candidates.IsEmpty()
			&& Attempt / AttemptsPerProduct < Row.Quantity; ++Attempt)
		{
			const TSubclassOf<AActor> Product = Candidates[Random.RandRange(0, Candidates.Num() - 1)];
			const UBodySetup* Body = FindSimpleCollision(FindProductMesh(Product));
			const FQuat TangentOffset = FRotator(0.0, Row.YawOffset, 0.0).Quaternion();
			const FBox TangentBounds = Body->AggGeom.CalcAABB(FTransform(TangentOffset));
			const double Reserve = TangentBounds.GetExtent().X + FMath::Max(0.0f, Clearance);
			if (EndDistance - StartDistance <= Reserve * 2.0 || (Spline && Spline->IsClosedLoop()))
			{
				continue;
			}

			const double Distance = Random.FRandRange(StartDistance + Reserve, EndDistance - Reserve);
			const FVector Center = Spline
				? FurnitureTransform.InverseTransformPosition(Spline->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World))
				: Row.Start + StraightDirection * Distance;
			const FVector Direction = Spline
				? FurnitureTransform.InverseTransformVector(Spline->GetDirectionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World)).GetSafeNormal2D()
				: StraightDirection;
			if (Direction.IsNearlyZero())
			{
				continue;
			}

			FHitResult Contact;
			bool bFoundContact = false;
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(FurnitureFill), false);
			for (UPrimitiveComponent* Support : Supports)
			{
				FHitResult Hit;
				if (Support->LineTraceComponent(Hit,
					FurnitureTransform.TransformPosition(Center + FVector::UpVector * ContactTolerance),
					FurnitureTransform.TransformPosition(Center - FVector::UpVector * ContactTolerance), Query)
					&& (!bFoundContact || Hit.Time < Contact.Time))
				{
					Contact = Hit;
					bFoundContact = true;
				}
			}
			if (!bFoundContact)
			{
				continue;
			}
			++Contacts;

			const FQuat Orientation = FRotator(0.0, Direction.Rotation().Yaw + Row.YawOffset, 0.0).Quaternion();
			const FBox LocalShape = Body->AggGeom.CalcAABB(FTransform::Identity);
			const FVector Base(LocalShape.GetCenter().X, LocalShape.GetCenter().Y, LocalShape.Min.Z - ContactTolerance);
			const FVector Location = FurnitureTransform.InverseTransformPosition(Contact.ImpactPoint) - Orientation.RotateVector(Base);
			const FWB_FurniturePlacement Placement{ Product, FTransform(Orientation, Location), RowIndex };
			if (ValidatePlacement(Placement, Supports, Generated))
			{
				Generated.Add(Placement);
				++Placed;
			}
		}

		Report.Add(FString::Printf(TEXT("%d: %d / %d"), RowIndex + 1, Placed, Row.Quantity));
		if (Placed < Row.Quantity)
		{
			UE_LOG(LogFurnitureFill, Warning, TEXT("%s row %d: placed %d of %d requested products (%d eligible classes, %d support hits)."),
				*Owner->GetName(), RowIndex + 1, Placed, Row.Quantity, Candidates.Num(), Contacts);
		}
	}

	Modify();
	Placements = MoveTemp(Generated);
	GenerationReport = MoveTemp(Report);
	RefreshPreview();
#endif
}

#if WITH_EDITOR
void UWB_FurnitureFillComponent::OnRegister()
{
	Super::OnRegister();
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		// Wait for the Blueprint's construction script to restore the physical root.
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
		{
			RefreshPreview();
			return false;
		}));
	}
}

void UWB_FurnitureFillComponent::OnUnregister()
{
	ClearPreview();
	Super::OnUnregister();
}

void UWB_FurnitureFillComponent::PostEditUndo()
{
	Super::PostEditUndo();
	RefreshPreview();
}

void UWB_FurnitureFillComponent::ClearPreview()
{
	for (AActor* Product : PreviewProducts)
	{
		if (IsValid(Product))
		{
			Product->Destroy(/*bNetForce=*/false, /*bShouldModifyLevel=*/false);
		}
	}
	PreviewProducts.Reset();

	for (USceneComponent* Guide : PreviewGuides)
	{
		if (IsValid(Guide))
		{
			Guide->DestroyComponent();
		}
	}
	PreviewGuides.Reset();
}

void UWB_FurnitureFillComponent::RefreshPreview()
{
	ClearPreview();
	AActor* Owner = GetOwner();
	USceneComponent* Root = Owner ? Owner->GetRootComponent() : nullptr;
	if (!IsRegistered() || !GetWorld() || GetWorld()->IsGameWorld() || !Root)
	{
		return;
	}

	constexpr EObjectFlags PreviewFlags = RF_Transient | RF_DuplicateTransient | RF_TextExportTransient;
	FActorSpawnParameters PreviewSpawn;
	PreviewSpawn.OverrideLevel = Owner->GetLevel();
	PreviewSpawn.ObjectFlags = PreviewFlags;
	PreviewSpawn.bTemporaryEditorActor = true;
	PreviewSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform FurnitureTransform = Owner->GetActorTransform();
	for (const FWB_FurniturePlacement& Placement : Placements)
	{
		if (!Placement.Product)
		{
			continue;
		}

		AActor* Product = GetWorld()->SpawnActor<AActor>(
			Placement.Product, Placement.LocalTransform * FurnitureTransform, PreviewSpawn);
		if (!Product)
		{
			continue;
		}

		Product->SetActorEnableCollision(false);
		Product->ForEachComponent<UPrimitiveComponent>(false, [](UPrimitiveComponent* Primitive)
		{
			Primitive->SetSimulatePhysics(false);
			Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Primitive->SetCanEverAffectNavigation(false);
		});
		Product->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
		FString ProductLabel = Placement.Product->GetName();
		ProductLabel.RemoveFromEnd(TEXT("_C"));
		Product->SetActorLabel(ProductLabel, /*bMarkDirty=*/false);
		PreviewProducts.Add(Product);
	}

	for (const FWB_FurnitureRow& Row : Rows)
	{
		if (Cast<USplineComponent>(Row.Spline.GetComponent(Owner)))
		{
			continue;
		}
		USplineComponent* Guide = NewObject<USplineComponent>(Owner, NAME_None, PreviewFlags);
		Guide->CreationMethod = EComponentCreationMethod::Instance;
		Guide->SetupAttachment(Root);
		Guide->SetSplinePoints({ Row.Start, Row.End }, ESplineCoordinateSpace::Local, true);
		Guide->SetDrawDebug(true);
		Guide->RegisterComponent();
		PreviewGuides.Add(Guide);
	}
}
#endif

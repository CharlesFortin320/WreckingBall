#include "Tools/CrateFill/WB_CrateFillComponent.h"

#include "Components/ChildActorComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "TimerManager.h"
#include "Tools/CrateFill/WB_CrateBedCollisionComponent.h"
#include "Tools/CrateFill/WB_CrateFillComposition.h"
#include "Tools/CrateFill/WB_CrateFillGroupComponent.h"
#include "Tools/CrateFill/WB_CrateFillSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBCrateFill, Log, All);

namespace WBCrateFillComponent
{
	constexpr EObjectFlags BuiltFlags = RF_Transient | RF_DuplicateTransient | RF_TextExportTransient;

	/** Technical cadence of the tip check while the crate is awake (s). */
	constexpr float TiltCheckInterval = 0.1f;

	/** Technical cadence of the bed shrink (s), the same as the debris. */
	constexpr float ShrinkUpdateInterval = 1.f / 30.f;

	/** Static mesh component without collision, attached to the fill, with the materials of the product. */
	template <typename T>
	T* MakeMesh(UWB_CrateFillComponent* Fill, const FWB_CrateFillPlacement& Placement)
	{
		T* Mesh = NewObject<T>(Fill->GetOwner(), NAME_None, BuiltFlags);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Placement.Mesh);
		for (int32 Slot = 0; Slot < Placement.Materials.Num(); ++Slot)
		{
			Mesh->SetMaterial(Slot, Placement.Materials[Slot]);
		}
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetupAttachment(Fill);
		return Mesh;
	}
}

UWB_CrateFillComponent::UWB_CrateFillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FName UWB_CrateFillComponent::GetGroupCrateName() const
{
	const AActor* Owner = GetOwner();
	const UChildActorComponent* Slot = Owner ? Cast<UChildActorComponent>(Owner->GetParentComponent()) : nullptr;
	return Slot ? Slot->GetFName() : NAME_None;
}

UWB_CrateFillComposition* UWB_CrateFillComponent::GetEffectiveComposition() const
{
	const AActor* Owner = GetOwner();
	const UChildActorComponent* Slot = Owner ? Cast<UChildActorComponent>(Owner->GetParentComponent()) : nullptr;
	const AActor* Group = Slot ? Slot->GetOwner() : nullptr;
	if (const UWB_CrateFillGroupComponent* Overrides = Group ? Group->FindComponentByClass<UWB_CrateFillGroupComponent>() : nullptr)
	{
		bool bFound = false;
		bool bFromLevel = false;
		UWB_CrateFillComposition* Override = Overrides->FindOverride(Slot->GetFName(), bFound, bFromLevel);
		if (bFound)
		{
			return Override;
		}
	}
	return Composition;
}

void UWB_CrateFillComponent::OnRegister()
{
	Super::OnRegister();
	RebuildFill();
}

void UWB_CrateFillComponent::OnUnregister()
{
	ClearFill();
	Super::OnUnregister();
}

void UWB_CrateFillComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	ClearFill();
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UWB_CrateFillComponent::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	if (World && World->IsGameWorld())
	{
		if (const UWB_CrateFillComposition* Fill = GetEffectiveComposition())
		{
			BuildPhysics(Fill);
		}
	}
}

void UWB_CrateFillComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TiltTimer);
		World->GetTimerManager().ClearTimer(ShrinkTimer);
	}
	if (UPrimitiveComponent* Body = CrateBody.Get())
	{
		Body->OnComponentHit.RemoveDynamic(this, &UWB_CrateFillComponent::HandleCrateHit);
	}
	Super::EndPlay(EndPlayReason);
}

void UWB_CrateFillComponent::ClearFill()
{
	for (UStaticMeshComponent* Mesh : FillComponents)
	{
		if (IsValid(Mesh))
		{
			Mesh->DestroyComponent();
		}
	}
	FillComponents.Reset();
	if (IsValid(BedCollision))
	{
		BedCollision->DestroyComponent();
	}
	BedCollision = nullptr;
	if (UPrimitiveComponent* Body = CrateBody.Get())
	{
		Body->OnComponentHit.RemoveDynamic(this, &UWB_CrateFillComponent::HandleCrateHit);
	}
	CrateBody.Reset();
	ShrinkStartTransforms.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TiltTimer);
		World->GetTimerManager().ClearTimer(ShrinkTimer);
	}
}

void UWB_CrateFillComponent::DestroyFreeObjects()
{
	for (const TWeakObjectPtr<AActor>& Free : FreeObjects)
	{
		if (AActor* Actor = Free.Get())
		{
			Actor->Destroy();
		}
	}
	FreeObjects.Reset();
}

TArray<AActor*> UWB_CrateFillComponent::GetFreeObjects() const
{
	TArray<AActor*> Alive;
	for (const TWeakObjectPtr<AActor>& Free : FreeObjects)
	{
		if (AActor* Actor = Free.Get())
		{
			Alive.Add(Actor);
		}
	}
	return Alive;
}

float UWB_CrateFillComponent::GetTiltAngle() const
{
	const double Cosine = FVector::DotProduct(StartUp, GetComponentQuat().GetUpVector());
	return static_cast<float>(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Cosine, -1.0, 1.0))));
}

UPrimitiveComponent* UWB_CrateFillComponent::FindCrateBody() const
{
	for (USceneComponent* Parent = GetAttachParent(); Parent; Parent = Parent->GetAttachParent())
	{
		if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Parent))
		{
			return Primitive;
		}
	}
	return nullptr;
}

void UWB_CrateFillComponent::RebuildFill()
{
	ClearFill();
	UWorld* World = GetWorld();
	const bool bPlaying = World && World->IsGameWorld() && HasBegunPlay();
	if (bPlaying)
	{
		// Rebuilt in game: the free objects of the previous fill go, so none is doubled.
		DestroyFreeObjects();
		bBedReleased = false;
	}
	const UWB_CrateFillComposition* Fill = GetEffectiveComposition();
	if (!World || !GetOwner() || !IsRegistered() || !Fill)
	{
		return;
	}
#if WITH_EDITORONLY_DATA
	if (bHiddenForPreview)
	{
		return;
	}
#endif

	// Bed: one instanced mesh per product mesh.
	TMap<UStaticMesh*, UInstancedStaticMeshComponent*> Instanced;
	for (const FWB_CrateFillPlacement& Placement : Fill->Bed)
	{
		if (!Placement.Mesh)
		{
			continue;
		}
		UInstancedStaticMeshComponent*& Bed = Instanced.FindOrAdd(Placement.Mesh);
		if (!Bed)
		{
			Bed = WBCrateFillComponent::MakeMesh<UInstancedStaticMeshComponent>(this, Placement);
			Bed->RegisterComponent();
			FillComponents.Add(Bed);
		}
		Bed->AddInstance(Placement.MeshTransform, false);
	}

	// Free layer: meshes in the editor; physics objects in game (BuildPhysics, from BeginPlay).
	if (!World->IsGameWorld())
	{
		for (const FWB_CrateFillPlacement& Placement : Fill->FreeObjects)
		{
			if (Placement.Mesh)
			{
				UStaticMeshComponent* Free = WBCrateFillComponent::MakeMesh<UStaticMeshComponent>(this, Placement);
				Free->SetRelativeTransform(Placement.MeshTransform);
				Free->RegisterComponent();
				FillComponents.Add(Free);
			}
		}
	}
	else if (bPlaying)
	{
		BuildPhysics(Fill);
	}
}

void UWB_CrateFillComponent::BuildPhysics(const UWB_CrateFillComposition* Fill)
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner || !Fill || bBedReleased)
	{
		return;
	}
	UPrimitiveComponent* Body = FindCrateBody();
	if (!Body)
	{
		UE_LOG(LogWBCrateFill, Warning, TEXT("%s: the Crate Fill component is not under a primitive (the body of the crate): no bed collision, no free objects."),
			*Owner->GetName());
		return;
	}
	CrateBody = Body;

	// Bed collision: one convex shape in the frame of this component, welded to the body of the crate (no mass).
	if (Fill->BedHeight > 0.f && Fill->BedCollisionCorners.Num() >= 4)
	{
		UWB_CrateBedCollisionComponent* Bed = NewObject<UWB_CrateBedCollisionComponent>(Owner, NAME_None, WBCrateFillComponent::BuiltFlags);
		if (Bed->SetCorners(Fill->BedCollisionCorners))
		{
			Bed->SetCollisionObjectType(Body->GetCollisionObjectType());
			Bed->SetCollisionResponseToChannels(Body->GetCollisionResponseToChannels());
			Bed->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			if (UPhysicalMaterial* Material = Body->BodyInstance.GetSimplePhysicalMaterial())
			{
				Bed->SetPhysMaterialOverride(Material);
			}
			Bed->SetupAttachment(Body);
			Bed->SetRelativeTransform(GetComponentTransform().GetRelativeTransform(Body->GetComponentTransform()));
			Bed->RegisterComponent();
			if (Body->IsSimulatingPhysics())
			{
				Bed->WeldTo(Body);
			}
			BedCollision = Bed;
		}
		else
		{
			UE_LOG(LogWBCrateFill, Warning, TEXT("%s: the bed collision of %s is flat: overwrite the composition."), *Owner->GetName(), *Fill->GetName());
		}
	}

	// Free layer: physics objects at the saved poses, asleep from the start.
	FActorSpawnParameters Spawn;
	Spawn.OverrideLevel = Owner->GetLevel();
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform Frame = GetComponentTransform();
	for (const FWB_CrateFillPlacement& Placement : Fill->FreeObjects)
	{
		if (!Placement.Product)
		{
			continue;
		}
		AActor* Free = World->SpawnActor<AActor>(Placement.Product, Placement.ActorTransform * Frame, Spawn);
		if (!Free)
		{
			continue;
		}
		TInlineComponentArray<UPrimitiveComponent*> Primitives(Free);
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			if (Primitive->IsSimulatingPhysics())
			{
				Primitive->PutRigidBodyToSleep();
			}
		}
		FreeObjects.Add(Free);
	}

	// Tip and impact watch.
	if (!Settings)
	{
		UE_LOG(LogWBCrateFill, Warning, TEXT("%s: the Crate Fill component has no Settings (DA_CrateFillSettings_*): the bed never disappears."),
			*Owner->GetName());
		return;
	}
	StartUp = GetComponentQuat().GetUpVector();
	// A crate that does not simulate has no settling: its hits count at once.
	bImpactArmed = !Body->IsSimulatingPhysics();
	Body->SetNotifyRigidBodyCollision(true);
	Body->OnComponentHit.AddUniqueDynamic(this, &UWB_CrateFillComponent::HandleCrateHit);
	World->GetTimerManager().SetTimer(TiltTimer, this, &UWB_CrateFillComponent::CheckTilt, WBCrateFillComponent::TiltCheckInterval, true);
}

void UWB_CrateFillComponent::CheckTilt()
{
	if (bBedReleased || !Settings)
	{
		return;
	}
	// A crate at rest cannot tip.
	const UPrimitiveComponent* Body = CrateBody.Get();
	if (Body && Body->IsSimulatingPhysics() && !Body->RigidBodyIsAwake())
	{
		// First rest: the settling of the start is over, hits count from now on.
		if (!bImpactArmed)
		{
			bImpactArmed = true;
			UE_LOG(LogWBCrateFill, Verbose, TEXT("%s: at rest, hits now count."), *GetOwner()->GetName());
		}
		return;
	}
	if (GetTiltAngle() > Settings->TipAngle)
	{
		UE_LOG(LogWBCrateFill, Log, TEXT("%s: tilted %.1f degrees (Tip Angle %.1f of %s): the bed disappears."), *GetOwner()->GetName(), GetTiltAngle(),
			Settings->TipAngle, *Settings->GetName());
		ReleaseBed();
	}
}

void UWB_CrateFillComponent::HandleCrateHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
	FVector NormalImpulse, const FHitResult& Hit)
{
	if (bBedReleased || !Settings || !bImpactArmed)
	{
		return;
	}
	// The free objects of the crate touch its bed: never a cause.
	if (OtherActor && FreeObjects.Contains(OtherActor))
	{
		return;
	}
	// The set at rest (floor, walls, shelves, destructibles not broken) only meets the crate when the crate moves: its landing or its fall is
	// the tip check's job. Only what simulates or moves (ball, player, other objects) can hit the crate.
	if (OtherComponent && !OtherComponent->IsSimulatingPhysics() && (!OtherActor || OtherActor->GetVelocity().IsNearlyZero()))
	{
		return;
	}
	if (NormalImpulse.Size() >= Settings->ImpactThreshold)
	{
		UE_LOG(LogWBCrateFill, Log, TEXT("%s: hit by %s, impulse %.0f (Impact Threshold %.0f of %s): the bed disappears."), *GetOwner()->GetName(),
			OtherActor ? *OtherActor->GetName() : TEXT("nothing"), NormalImpulse.Size(), Settings->ImpactThreshold, *Settings->GetName());
		// After the hit dispatch: the bed collision is unwelded from the body that is being notified.
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UWB_CrateFillComponent::ReleaseBed));
		}
	}
}

void UWB_CrateFillComponent::ReleaseBed()
{
	UWorld* World = GetWorld();
	if (bBedReleased || !World || !World->IsGameWorld())
	{
		return;
	}
	bBedReleased = true;
	UPrimitiveComponent* Body = CrateBody.Get();
	// In game the fill components are the bed only. Its collision goes at once (unwelded from the crate), so the free objects fall; the
	// bed itself shrinks to nothing over Bed Shrink Duration, like the debris, then the fill is cleared.
	const float ShrinkDuration = Settings ? Settings->BedShrinkDuration : 0.f;
	if (ShrinkDuration > 0.f && FillComponents.Num() > 0)
	{
		if (IsValid(BedCollision))
		{
			BedCollision->DestroyComponent();
		}
		BedCollision = nullptr;
		if (Body)
		{
			Body->OnComponentHit.RemoveDynamic(this, &UWB_CrateFillComponent::HandleCrateHit);
		}
		World->GetTimerManager().ClearTimer(TiltTimer);

		ShrinkStartTransforms.Reset();
		for (UStaticMeshComponent* Mesh : FillComponents)
		{
			TArray<FTransform>& Start = ShrinkStartTransforms.AddDefaulted_GetRef();
			if (const UInstancedStaticMeshComponent* Instanced = Cast<UInstancedStaticMeshComponent>(Mesh))
			{
				Start.SetNum(Instanced->GetInstanceCount());
				for (int32 Index = 0; Index < Start.Num(); ++Index)
				{
					Instanced->GetInstanceTransform(Index, Start[Index], false);
				}
			}
		}
		ShrinkStartTime = World->GetTimeSeconds();
		World->GetTimerManager().SetTimer(ShrinkTimer, this, &UWB_CrateFillComponent::UpdateBedShrink, WBCrateFillComponent::ShrinkUpdateInterval, true);
	}
	else
	{
		ClearFill();
	}
	for (const TWeakObjectPtr<AActor>& Free : FreeObjects)
	{
		if (AActor* Actor = Free.Get())
		{
			TInlineComponentArray<UPrimitiveComponent*> Primitives(Actor);
			for (UPrimitiveComponent* Primitive : Primitives)
			{
				if (Primitive->IsSimulatingPhysics())
				{
					Primitive->WakeAllRigidBodies();
				}
			}
		}
	}
	if (Body && Body->IsSimulatingPhysics())
	{
		Body->WakeAllRigidBodies();
	}
	OnBedReleased.Broadcast();
}

void UWB_CrateFillComponent::UpdateBedShrink()
{
	UWorld* World = GetWorld();
	const float Duration = Settings ? Settings->BedShrinkDuration : 0.f;
	const float Alpha = (World && Duration > 0.f) ? FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - ShrinkStartTime) / Duration), 0.f, 1.f) : 1.f;
	if (Alpha >= 1.f)
	{
		ClearFill();
		return;
	}
	const float Scale = FMath::Max(1.f - Alpha, UE_KINDA_SMALL_NUMBER);
	for (int32 MeshIndex = 0; MeshIndex < FillComponents.Num() && MeshIndex < ShrinkStartTransforms.Num(); ++MeshIndex)
	{
		UInstancedStaticMeshComponent* Instanced = Cast<UInstancedStaticMeshComponent>(FillComponents[MeshIndex]);
		const TArray<FTransform>& Start = ShrinkStartTransforms[MeshIndex];
		if (!IsValid(Instanced) || Start.Num() != Instanced->GetInstanceCount())
		{
			continue;
		}
		// Each object shrinks on its own pivot.
		TArray<FTransform> Shrunk = Start;
		for (FTransform& Transform : Shrunk)
		{
			Transform.SetScale3D(Transform.GetScale3D() * Scale);
		}
		Instanced->BatchUpdateInstancesTransforms(0, Shrunk, false, true, false);
	}
}

#if WITH_EDITOR
void UWB_CrateFillComponent::SetHiddenForPreview(bool bHidden)
{
	if (bHiddenForPreview != bHidden)
	{
		bHiddenForPreview = bHidden;
		RebuildFill();
	}
}

void UWB_CrateFillComponent::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	RebuildFill();
}
#endif

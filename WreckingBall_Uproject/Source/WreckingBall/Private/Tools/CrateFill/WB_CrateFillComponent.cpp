#include "Tools/CrateFill/WB_CrateFillComponent.h"

#include "Components/ChildActorComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Tools/CrateFill/WB_CrateFillComposition.h"
#include "Tools/CrateFill/WB_CrateFillGroupComponent.h"

namespace WBCrateFillComponent
{
	constexpr EObjectFlags BuiltFlags = RF_Transient | RF_DuplicateTransient | RF_TextExportTransient;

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
}

void UWB_CrateFillComponent::RebuildFill()
{
	ClearFill();
	UWorld* World = GetWorld();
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

	// Free layer: shown in the editor only until the physics objects come (lot 4).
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

#pragma once

#include "CoreMinimal.h"
#include "WB_CrateFillTypes.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UWB_CrateFillComposition;

/** One product of a crate fill recipe (devis remplissage-caisses, lot 2): a physics object Blueprint and its weight in the draw. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_CrateFillEntry
{
	GENERATED_BODY()

	/** Physics object Blueprint (BP_PO_*) to draw. Its physics profile must be in the allowed list of Project Settings > Editor > WB Tools > Crate Fill. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crate Fill")
	TSubclassOf<AActor> Product;

	/** Relative weight in the draw. 0 leaves the entry out; a single entry gives a crate of one product. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crate Fill", meta = (ClampMin = "0"))
	float Weight = 1.f;
};

/** One generated object of a crate fill: a bed instance or a free physics object, in the frame of the crate profile component. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_CrateFillPlacement
{
	GENERATED_BODY()

	/** Physics object Blueprint this object comes from. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	TSubclassOf<AActor> Product;

	/** Static mesh shown (the mesh of the Blueprint). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	TObjectPtr<UStaticMesh> Mesh;

	/** Transform of the product actor, in the frame of the crate profile component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	FTransform ActorTransform;

	/** Transform of the mesh, in the frame of the crate profile component (actor transform with the mesh offset of the Blueprint). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	FTransform MeshTransform;

	/** Materials of the mesh in the Blueprint (its overrides included), by slot. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	TArray<TObjectPtr<UMaterialInterface>> Materials;
};

/** Composition given to one crate of a group (devis remplissage-caisses, lot 3), in place of the composition of the crate Blueprint. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_CrateFillOverride
{
	GENERATED_BODY()

	/** Name of the Child Actor component of the crate in the group Blueprint (Crate_01...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	FName Crate;

	/** Composition shown in this crate. Empty: the crate shows no fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	TObjectPtr<UWB_CrateFillComposition> Composition;
};

#pragma once

#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "WB_FurnitureFillComponent.generated.h"

class UPrimitiveComponent;
struct FChaosBreakEvent;

UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design"))
class WRECKINGBALL_API UWB_FurnitureProductCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Physical object Blueprints eligible for this catalog. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furniture Fill")
	TArray<TSubclassOf<AActor>> Products;
};

USTRUCT(BlueprintType)
struct FWB_FurnitureRow
{
	GENERATED_BODY()

	/** Left end of the usable row in furniture space, at the top of the shelf. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill")
	FVector Start = FVector::ZeroVector;

	/** Right end of the usable row in furniture space, at the top of the shelf. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill")
	FVector End = FVector::ZeroVector;

	/** Maximum number of products to place on this row. Zero leaves it empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill", meta = (ClampMin = "0"))
	int32 Quantity = 0;

	/** Catalogs eligible for this row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill")
	TArray<TObjectPtr<UWB_FurnitureProductCatalog>> Catalogs;

	/** Product yaw offset in degrees relative to the row direction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill")
	float YawOffset = 0.0f;

	/** Optional open spline on the furniture actor. Leave unset to use Start and End. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.SplineComponent"))
	FComponentReference Spline;

	/** Start of the usable spline interval, as a fraction of its total arc length. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill", meta = (ClampMin = "0", ClampMax = "1"))
	float SplineStart = 0.0f;

	/** End of the usable spline interval, as a fraction of its total arc length. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill", meta = (ClampMin = "0", ClampMax = "1"))
	float SplineEnd = 1.0f;
};

USTRUCT()
struct FWB_FurniturePlacement
{
	GENERATED_BODY()

	/** Physical object class stored in the generated composition. */
	UPROPERTY(VisibleAnywhere, Category = "Furniture Fill")
	TSubclassOf<AActor> Product;

	/** Saved transform relative to the furniture actor. */
	UPROPERTY(VisibleAnywhere, Category = "Furniture Fill")
	FTransform LocalTransform;

	/** Index of the source row in the furniture settings. */
	UPROPERTY(VisibleAnywhere, Category = "Furniture Fill")
	int32 RowIndex = INDEX_NONE;
};

UCLASS(ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_FurnitureFillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Rows to fill. Coordinates are relative to the furniture actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill")
	TArray<FWB_FurnitureRow> Rows;

	/** Collision components that support or obstruct products. Empty uses the static mesh root. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
	TArray<FComponentReference> SupportComponents;

	/** Optional Geometry Collection whose first break disables the explicitly configured support proxies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill", meta = (UseComponentPicker, AllowedClasses = "/Script/GeometryCollectionEngine.GeometryCollectionComponent"))
	FComponentReference BreakableSupport;

	/** Minimum horizontal clearance around products, in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Furniture Fill", meta = (ClampMin = "0"))
	float Clearance = 0.0f;

	/** Generate and save a new composition on this furniture instance. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Furniture Fill", meta = (DisplayName = "Aléatoire"))
	void Randomize();

	/** Composition generated in the editor and reused at runtime. */
	UPROPERTY(VisibleInstanceOnly, Category = "Furniture Fill")
	TArray<FWB_FurniturePlacement> Placements;

	/** Last generation count for each row. */
	UPROPERTY(VisibleInstanceOnly, Category = "Furniture Fill")
	TArray<FString> GenerationReport;

protected:
	virtual void BeginPlay() override;

#if WITH_EDITOR
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void PostEditUndo() override;
#endif

private:
	UFUNCTION()
	void OnSupportBroken(const FChaosBreakEvent& BreakEvent);

	TArray<TWeakObjectPtr<AActor>> SpawnedProducts;

	void FindSupports(TArray<UPrimitiveComponent*>& OutSupports) const;
	bool ValidatePlacement(const FWB_FurniturePlacement& Placement, const TArray<UPrimitiveComponent*>& Supports,
		const TArray<FWB_FurniturePlacement>& Occupied) const;

#if WITH_EDITOR
	void RefreshPreview();
	void ClearPreview();
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(Transient, DuplicateTransient)
	TArray<TObjectPtr<AActor>> PreviewProducts;

	UPROPERTY(Transient, DuplicateTransient)
	TArray<TObjectPtr<USceneComponent>> PreviewGuides;
#endif
};

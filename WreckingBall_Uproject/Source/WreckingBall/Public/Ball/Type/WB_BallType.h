#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_BallType.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UTexture2D;

/**
 * A ball the players can choose in the menu and play the match with (devis nettoyage-doublons, lot B). Parent of the Blueprint PDA_BallType,
 * whose Data Assets (DA_Ball_*) keep their values: the property names are the ones of the old Blueprint variables.
 * The ball choices of the players are kept by UWB_BallSelectionSubsystem; the match ball is spawned by UWB_BallSpawnComponent.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Ball"))
class WRECKINGBALL_API UWB_BallType : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Ball name shown in menus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball")
	FText DisplayName;

	/** Mesh shown in the ball selection preview. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball")
	TObjectPtr<UStaticMesh> PreviewMesh;

	/** Optional material override for the preview mesh. Empty keeps the mesh material. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball")
	TObjectPtr<UMaterialInterface> PreviewMaterial;

	/** Ball Blueprint spawned in the match when this ball type is picked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball")
	TSoftClassPtr<AActor> BallClass;

	/** Icon of the ball in the menus (stations, launch), captured from Preview Mesh by WB Tools > Content > UI Captures. Capture again instead of setting it by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball")
	TObjectPtr<UTexture2D> Icon;
};

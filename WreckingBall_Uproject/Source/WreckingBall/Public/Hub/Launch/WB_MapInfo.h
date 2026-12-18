#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_MapInfo.generated.h"

class UTexture2D;
class UWorld;

/** One match map as the players see it in the launch (devis main-menu-hub, lot L): name, picture and level. Listed in UWB_LaunchRulesData::Maps. */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Match"))
class WRECKINGBALL_API UWB_MapInfo : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Name of the map shown in the carousel and the draw. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	FText DisplayName;

	/** Picture of the map (T_MapShot_*, made by WB Tools > Content > UI Captures). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<UTexture2D> Picture;

	/** Level the match travels to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	TSoftObjectPtr<UWorld> Level;

	/** Plan of the map shown in the middle of the loading screen. Empty (default): the generic soccer field is shown. For the day the layouts are final. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map|Loading")
	TSoftObjectPtr<UTexture2D> LoadingPlanTexture;
};

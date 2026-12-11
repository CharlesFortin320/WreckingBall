#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_HubStationData.generated.h"

/**
 * Settings of one hub station (devis fondations-hub, lot 7): one DA_HubStation_<Name> per station, read by AWB_HubStation_Base.
 * The walk to the anchor, the camera move and the menus come later (H1, H3, H6): this skeleton only places the character.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Hub"))
class WRECKINGBALL_API UWB_HubStationData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The station opens a menu for its user (Cosmetic, Ball...). Off: a station without a menu, used with RequestStationAction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	bool bHasMenu = true;

	/** One player's request brings in every local player of its machine, one anchor each (shared stations like the Cosmetic one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station")
	bool bPullsAllLocalPlayers = false;

	/** How many players of the same machine can use the station at once. Players of other machines are always accepted while an anchor is free. Ignored with bPullsAllLocalPlayers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station", meta = (ClampMin = "1", ClampMax = "4", EditCondition = "!bPullsAllLocalPlayers"))
	int32 MaxUsersPerMachine = 1;
};

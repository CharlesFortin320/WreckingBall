#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_HubStationData.generated.h"

/**
 * Settings of one hub station (devis fondations-hub, lot 7): one DA_HubStation_<Name> per station, read by AWB_HubStation_Base.
 * The walk to the anchor comes later (H3): the character is placed at its anchor.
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

	/** The view moves to the Camera component of the station while local players use it, then back to the previous view. Off: the camera does not change. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bUsesStationCamera = false;

	/** Length of the camera move to the station. 0 = hard cut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bUsesStationCamera"))
	float CameraBlendInTime = 0.6f;

	/** Length of the camera move back to the hub view. 0 = hard cut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bUsesStationCamera"))
	float CameraBlendOutTime = 0.6f;

	/** Shape of both camera moves: 1 = constant speed, higher = softer start and stop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "1", EditCondition = "bUsesStationCamera"))
	float CameraBlendExponent = 2.f;

	/** Seconds between the entry and the opening of the menu (OnLocalStationOpened), so the menu can come near the end of the camera move. 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Station", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bHasMenu"))
	float MenuOpenDelay = 0.f;
};

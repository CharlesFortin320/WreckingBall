#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_LaunchRulesData.generated.h"

class UWB_MapInfo;

/**
 * Every setting of the match launch in one place (DA_LaunchRules, devis main-menu-hub lot L): length of each step, maps, default team colors.
 * Set in Project Settings > Game > Wrecking Ball Session; read with GetLaunchRules. Team size: MaxPlayersPerTeam of the session rules.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Match"))
class WRECKINGBALL_API UWB_LaunchRulesData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Seconds to accept or refuse a proposed match. A player without an answer at the end cancels the launch (HM-23). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Steps", meta = (ClampMin = "1", Units = "s"))
	float VoteDuration = 30.f;

	/** Seconds to choose a team. At the end, a player left in the middle goes to the team with the most room (HM-25). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Steps", meta = (ClampMin = "1", Units = "s"))
	float TeamDuration = 30.f;

	/** Seconds to choose a map. At the end, the map a player has in front of it counts as its choice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Steps", meta = (ClampMin = "1", Units = "s"))
	float MapDuration = 30.f;

	/** Seconds of the 3-2-1 between two steps, over "Ready!" (HM-26). It also lets the network catch up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Steps", meta = (ClampMin = "0", Units = "s"))
	float StepCountdown = 3.f;

	/** Draw: seconds the frame jumps from picture to picture before it stops on the winner (HM-27). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw", meta = (ClampMin = "0", Units = "s"))
	float DrawRollDuration = 4.3f;

	/** Draw: seconds the winning map stays on screen before the last 3-2-1 and the travel to the match. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Draw", meta = (ClampMin = "0", Units = "s"))
	float DrawResultDuration = 2.7f;

	/** Maps of the carousel, in order. A map missing here cannot be played from the hub. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Maps")
	TArray<TObjectPtr<UWB_MapInfo>> Maps;

	/** Color of team 0 (left side) when the launch starts: index in Choosable Teams of the team definitions (DA_TeamDefinitions). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Teams", meta = (ClampMin = "0"))
	int32 DefaultColorTeam0 = 0;

	/** Color of team 1 (right side) when the launch starts: index in Choosable Teams of the team definitions. Must differ from the color of team 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Launch|Teams", meta = (ClampMin = "0"))
	int32 DefaultColorTeam1 = 1;

	/** Launch rules of the project. None, with a warning in the log, when the project setting is empty: no match can then be proposed. */
	UFUNCTION(BlueprintPure, Category = "Launch")
	static const UWB_LaunchRulesData* GetLaunchRules();
};

#pragma once

#include "CoreMinimal.h"
#include "Components/ArrowComponent.h"
#include "WB_GoalkeeperSpawnComponent.generated.h"

/**
 * Where the goalkeeper of a team appears, at kickoff and after each goal (devis match 4v4, lot 2): the Match.Place.Goalkeeper place.
 * Added to BP_GoalPost_01, in front of the goal mouth, on the floor; its arrow (editor only) gives the facing. Its team is the one that defends
 * the goal (DefendingTeamIndex of the UWB_TeamGoalComponent of the same actor), so each goalkeeper appears at its own goal.
 */
UCLASS(Blueprintable, ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_GoalkeeperSpawnComponent : public UArrowComponent
{
	GENERATED_BODY()

public:
	UWB_GoalkeeperSpawnComponent();

	/** Team whose goalkeeper appears here: the DefendingTeamIndex of the goal of the same actor. -1 when the actor has no UWB_TeamGoalComponent. */
	UFUNCTION(BlueprintPure, Category = "GoalkeeperSpawn")
	int32 GetDefendingTeamIndex() const;

	/** Goalkeeper spawn of TeamIndex in the world. None when there is none; a warning is logged when there are several (the first one is used). */
	UFUNCTION(BlueprintPure, Category = "GoalkeeperSpawn", meta = (WorldContext = "WorldContextObject"))
	static UWB_GoalkeeperSpawnComponent* FindForTeam(const UObject* WorldContextObject, int32 TeamIndex);

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	/** Spawns of every world (filtered by world on query). */
	static TArray<TWeakObjectPtr<UWB_GoalkeeperSpawnComponent>> Registry;
};

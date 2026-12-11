#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WB_BallSpawnComponent.generated.h"

class UWB_BallType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnBallSpawned, AActor*, Ball);

/**
 * Spawns the match ball at the kickoff spot (devis nettoyage-doublons, lot B). Lives on BP_SoccerGamemode, replaces the placed BP_SpawnManager.
 * The ball is drawn among the choices of the players (AWB_GameMode_Base::PickMatchBallType), else DefaultBallType. Bind OnBallSpawned to make it the active ball.
 */
UCLASS(ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_BallSpawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Ball of the match when no player has chosen one (map opened directly, no menu). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball|Spawn")
	TObjectPtr<UWB_BallType> DefaultBallType;

	/** Balls the debug key cycles through (DebugCycleBall), in order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball|Spawn|Debug")
	TArray<TObjectPtr<UWB_BallType>> DebugBallTypes;

	/** Seconds the name of the debug ball stays shown above it after DebugCycleBall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball|Spawn|Debug", meta = (ClampMin = "0"))
	float DebugLabelDuration = 2.f;

	/** Fired after a ball was spawned and put on the floor (match ball or debug ball). */
	UPROPERTY(BlueprintAssignable, Category = "Ball|Spawn")
	FWB_OnBallSpawned OnBallSpawned;

	/** Spawns the match ball (players' choice, else DefaultBallType) at the kickoff spot. Returns the ball, None when it could not spawn (see the log). */
	UFUNCTION(BlueprintCallable, Category = "Ball|Spawn")
	AActor* SpawnMatchBall();

	/** Debug: replaces the balls in play with the next ball of DebugBallTypes (the holder drops it first) and shows its name above it. */
	UFUNCTION(BlueprintCallable, Category = "Ball|Spawn|Debug")
	void DebugCycleBall();

private:
	/** Spawns BallType at the kickoff spot, puts it on the floor and fires OnBallSpawned. None when the type has no ball class. */
	AActor* SpawnBall(const UWB_BallType* BallType, ESpawnActorCollisionHandlingMethod CollisionHandling);

	/** Index in DebugBallTypes of the last ball spawned by DebugCycleBall. */
	int32 DebugBallIndex = -1;
};

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_ProfileSaveGame.generated.h"

class UWB_BallType;

/**
 * Local save of this machine (hub foundations, lot 3): look and starting ball of each local player (P1-P4).
 * Read and written by UWB_ProfileSubsystem only. Index 0 is P1.
 */
UCLASS()
class WRECKINGBALL_API UWB_ProfileSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Version of this save layout. Raised when a field changes meaning, so an old save can be upgraded. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Profile")
	int32 SaveVersion = 1;

	/** Look of each local player, P1 first. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Profile")
	TArray<FWB_PlayerLook> LocalPlayerLooks;

	/** Starting ball chosen by each local player, P1 first. Empty = no choice (the match picks its usual ball). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Profile")
	TArray<TSoftObjectPtr<UWB_BallType>> LocalPlayerBalls;
};

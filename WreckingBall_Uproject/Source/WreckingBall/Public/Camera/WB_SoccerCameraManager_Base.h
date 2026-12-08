#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "WB_SoccerCameraManager_Base.generated.h"

class AWB_SoccerCamera_Base;
class USceneComponent;

/**
 * Camera manager of the local players (devis nettoyage-doublons, lot C). Parent of CAMM_SoccerPlayer.
 * The camera manager of Player 1 spawns the shared match camera (SharedCameraClass) at the kickoff spot and makes it the view of Player 1;
 * the other players share the same screen. The characters read their move axes from GetSharedCameraView.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_SoccerCameraManager_Base : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	/** Camera spawned for the whole match (BP_SoccerCamera). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	TSubclassOf<AWB_SoccerCamera_Base> SharedCameraClass;

	/** Player 1 only: spawns the shared camera at the kickoff spot (once) and makes it the view of Player 1. Does nothing for the other players. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetUpSharedCamera();

	/** Shared match camera. None before SetUpSharedCamera, and for the camera managers of the other players. */
	UFUNCTION(BlueprintPure, Category = "Camera")
	AWB_SoccerCamera_Base* GetSharedCamera() const { return SharedCamera; }

	/** View of the shared match camera (its Camera component), to turn the stick input into a world direction. None without a shared camera. */
	UFUNCTION(BlueprintPure, Category = "Camera", meta = (WorldContext = "WorldContextObject"))
	static USceneComponent* GetSharedCameraView(const UObject* WorldContextObject);

private:
	UPROPERTY(Transient)
	TObjectPtr<AWB_SoccerCamera_Base> SharedCamera;
};

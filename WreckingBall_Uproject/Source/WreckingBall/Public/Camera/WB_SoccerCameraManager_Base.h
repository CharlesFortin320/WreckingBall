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
 * StartTransitionToSharedCamera moves the view smoothly from another view (the welcome camera of the hub) to the shared camera.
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

	/** Shared camera of this machine (the one of Player 1), whoever asks. None without a shared camera. */
	static AWB_SoccerCamera_Base* FindSharedCamera(const UObject* WorldContextObject);

	/** View of the shared match camera (its Camera component), to turn the stick input into a world direction. None without a shared camera. */
	UFUNCTION(BlueprintPure, Category = "Camera", meta = (WorldContext = "WorldContextObject"))
	static USceneComponent* GetSharedCameraView(const UObject* WorldContextObject);

	/**
	 * Makes the shared camera the view, with a smooth move from the view of From (e.g. the welcome camera): Transition settings of the shared
	 * camera's profile (holds the starting view for TransitionStartDelay, then accelerates, constant speed, slows down). The shared camera keeps moving during the transition; the view ends on it.
	 * From empty, or TransitionStartDelay and TransitionDuration both 0: hard cut. Returns false, with a warning, when there is no shared camera (nothing changes).
	 */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	bool StartTransitionToSharedCamera(AActor* From);

	/**
	 * Progress in time (0 to 1) of the move started by StartTransitionToSharedCamera: 0 during TransitionStartDelay, then elapsed / TransitionDuration.
	 * 1 when no transition runs.
	 */
	UFUNCTION(BlueprintPure, Category = "Camera", meta = (ReturnDisplayName = "Progress"))
	float GetTransitionProgress() const;

	/** True while StartTransitionToSharedCamera is holding (start delay) or moving the view. */
	UFUNCTION(BlueprintPure, Category = "Camera")
	bool IsTransitionRunning() const { return TransitionFrom.IsValid(); }

protected:
	virtual void DoUpdateCamera(float DeltaTime) override;

private:
	/** View the running transition starts from; empty when no transition runs. */
	TWeakObjectPtr<AActor> TransitionFrom;

	/** Seconds since the start of the running transition. */
	float TransitionTime = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<AWB_SoccerCamera_Base> SharedCamera;
};

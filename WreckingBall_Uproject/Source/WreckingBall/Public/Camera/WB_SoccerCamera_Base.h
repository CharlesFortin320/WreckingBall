#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameplayCameraActorBase.h"
#include "GameplayTagContainer.h"
#include "WB_SoccerCamera_Base.generated.h"

class UCameraComponent;
class UWB_SoccerCameraProfile;

/**
 * Shared match camera (devis nettoyage-doublons, lot C). Parent of BP_SoccerCamera, which holds the Spring Arm and Camera components.
 * Every frame it moves toward the point the camera mode wants to frame (UWB_CameraModeComponent::ComputeCameraTarget) and applies the
 * arm length of CameraProfile. Spawned by AWB_SoccerCameraManager_Base; the ball to follow is given by SetFollowedBall.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_SoccerCamera_Base : public AGameplayCameraActorBase
{
	GENERATED_BODY()

public:
	AWB_SoccerCamera_Base(const FObjectInitializer& ObjectInitializer);

	/** Framing settings of the camera (follow speed, arm length, angles...). Applied to the Spring Arm and the Camera in the Construction Script. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	TObjectPtr<UWB_SoccerCameraProfile> CameraProfile;

	/** Ball the camera frames in the Ball mode. None: the camera only follows Player 1 (Player1 mode) or stays still. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetFollowedBall(AActor* Ball);

	/** Sets the start camera mode of the map (see UWB_CameraModeComponent::ApplyStartMode). GameModeDefault: the DefaultCameraMode of the GameMode. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void StartCameraMode(FGameplayTag GameModeDefault);

	/** The Camera component of this actor (the view the players see). */
	UFUNCTION(BlueprintPure, Category = "Camera")
	UCameraComponent* GetViewCamera() const;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	/** Ball framed in the Ball mode. */
	TWeakObjectPtr<AActor> FollowedBall;

	/** Walk direction of the followed carrier at the previous frame (kept for the framing of ComputeCameraTarget). */
	FVector LastCarrierDirection = FVector::ZeroVector;
};

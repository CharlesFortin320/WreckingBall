#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameplayCameraActorBase.h"
#include "GameplayTagContainer.h"
#include "WB_SoccerCamera_Base.generated.h"

class UCameraComponent;
class UWB_HubCameraFramingComponent;
class UWB_HubCameraProfile;
class UWB_HubLeashComponent;
class UWB_HubRecallWatchComponent;
class UWB_SoccerCameraProfile;

/**
 * Shared match camera (devis nettoyage-doublons, lot C). Parent of BP_SoccerCamera, which holds the Spring Arm and Camera components.
 * Every frame it moves toward the point the camera mode wants to frame (UWB_CameraModeComponent::ComputeCameraTarget) and applies the
 * arm length of CameraProfile. In Camera.Mode.HubLocalPlayers (hub), it frames the local players with HubCameraProfile instead (HubFraming). Spawned by AWB_SoccerCameraManager_Base; the ball to follow is given by SetFollowedBall.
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

	/** Framing settings of the hub (DA_HubCameraProfile_Default), used in Camera.Mode.HubLocalPlayers only. Read every frame: can be tuned while playing. Empty: the hub camera does not move (warning in the log). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	TObjectPtr<UWB_HubCameraProfile> HubCameraProfile;

	/** Framing of the local players in the hub. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UWB_HubCameraFramingComponent> HubFraming;

	/** Leash of P2 to P4 in the hub. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UWB_HubLeashComponent> HubLeash;

	/** Return to the center of the players left out, in the hub. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UWB_HubRecallWatchComponent> HubRecallWatch;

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
	/** Camera.Mode.HubLocalPlayers: one frame of the hub camera. */
	void TickHubCamera(float DeltaSeconds);

	/** Width / height of the image: the constrained one of the Camera, else the one of the window. */
	float GetImageAspect() const;

	/** The hub settings are on the Spring Arm and the Camera: put CameraProfile back when the mode changes. */
	bool bHubViewApplied = false;

	/** Rotation of the Spring Arm before the hub settings. */
	FRotator MatchArmRotation = FRotator::ZeroRotator;

	/** The missing HubCameraProfile was already reported. */
	bool bWarnedNoHubProfile = false;

	/** Ball framed in the Ball mode. */
	TWeakObjectPtr<AActor> FollowedBall;

	/** Walk direction of the followed carrier at the previous frame (kept for the framing of ComputeCameraTarget). */
	FVector LastCarrierDirection = FVector::ZeroVector;
};

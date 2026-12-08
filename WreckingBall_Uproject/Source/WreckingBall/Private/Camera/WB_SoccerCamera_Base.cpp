#include "Camera/WB_SoccerCamera_Base.h"

#include "Camera/CameraComponent.h"
#include "Camera/WB_CameraModeComponent.h"
#include "Camera/WB_SoccerCameraProfile.h"
#include "GameFramework/SpringArmComponent.h"

AWB_SoccerCamera_Base::AWB_SoccerCamera_Base(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
}

void AWB_SoccerCamera_Base::SetFollowedBall(AActor* Ball)
{
	FollowedBall = Ball;
}

void AWB_SoccerCamera_Base::StartCameraMode(FGameplayTag GameModeDefault)
{
	if (UWB_CameraModeComponent* Modes = UWB_CameraModeComponent::GetCameraModeComponent(this))
	{
		Modes->ApplyStartMode(GameModeDefault);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_SoccerCamera (%s): the camera manager of Player 1 has no camera mode component: start mode not set."), *GetName());
	}
}

UCameraComponent* AWB_SoccerCamera_Base::GetViewCamera() const
{
	return FindComponentByClass<UCameraComponent>();
}

void AWB_SoccerCamera_Base::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UWB_SoccerCameraProfile::ApplyCameraProfile(CameraProfile, FindComponentByClass<USpringArmComponent>(), GetViewCamera());
}

void AWB_SoccerCamera_Base::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!CameraProfile)
	{
		return;
	}

	const UWB_CameraModeComponent* Modes = UWB_CameraModeComponent::GetCameraModeComponent(this);
	FVector Target;
	FVector Direction;
	if (Modes && Modes->ComputeCameraTarget(CameraProfile, FollowedBall.Get(), GetViewCamera(), LastCarrierDirection, Target, Direction))
	{
		LastCarrierDirection = Direction;
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), Target, DeltaSeconds, CameraProfile->BallFollowSpeed));
	}

	if (USpringArmComponent* SpringArm = FindComponentByClass<USpringArmComponent>())
	{
		SpringArm->TargetArmLength = CameraProfile->ArmLength;
	}
}

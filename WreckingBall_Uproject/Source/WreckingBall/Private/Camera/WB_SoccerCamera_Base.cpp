#include "Camera/WB_SoccerCamera_Base.h"

#include "Camera/CameraComponent.h"
#include "Camera/Hub/WB_HubCameraFramingComponent.h"
#include "Camera/Hub/WB_HubCameraProfile.h"
#include "Camera/Hub/WB_HubLeashComponent.h"
#include "Camera/Hub/WB_HubRecallWatchComponent.h"
#include "Camera/WB_CameraModeComponent.h"
#include "Camera/WB_CameraTags.h"
#include "Camera/WB_SoccerCameraProfile.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"

AWB_SoccerCamera_Base::AWB_SoccerCamera_Base(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	HubFraming = CreateDefaultSubobject<UWB_HubCameraFramingComponent>(TEXT("HubFraming"));
	HubLeash = CreateDefaultSubobject<UWB_HubLeashComponent>(TEXT("HubLeash"));
	HubRecallWatch = CreateDefaultSubobject<UWB_HubRecallWatchComponent>(TEXT("HubRecallWatch"));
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
	if (Modes && Modes->GetCameraMode().MatchesTagExact(WBTags::Camera_Mode_HubLocalPlayers))
	{
		TickHubCamera(DeltaSeconds);
		return;
	}
	if (bHubViewApplied)
	{
		bHubViewApplied = false;
		HubRecallWatch->StopRecalls();
		USpringArmComponent* Arm = FindComponentByClass<USpringArmComponent>();
		if (Arm)
		{
			Arm->SetRelativeRotation(MatchArmRotation);
		}
		UWB_SoccerCameraProfile::ApplyCameraProfile(CameraProfile, Arm, GetViewCamera());
	}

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

void AWB_SoccerCamera_Base::TickHubCamera(float DeltaSeconds)
{
	if (!HubCameraProfile)
	{
		if (!bWarnedNoHubProfile)
		{
			bWarnedNoHubProfile = true;
			UE_LOG(LogTemp, Warning, TEXT("WB_SoccerCamera (%s): no HubCameraProfile (DA_HubCameraProfile_Default expected): the hub camera does not move."), *GetName());
		}
		return;
	}
	USpringArmComponent* SpringArm = FindComponentByClass<USpringArmComponent>();
	UCameraComponent* Camera = GetViewCamera();
	if (!SpringArm || !Camera)
	{
		return;
	}
	HubLeash->SetFraming(HubFraming);
	HubRecallWatch->SetFraming(HubFraming);
	FVector Focus;
	float Distance = 0.f;
	if (!HubFraming->UpdateFraming(*HubCameraProfile, GetImageAspect(), DeltaSeconds, Focus, Distance))
	{
		return;
	}
	// The framing has its own smoothing: no lag of the Spring Arm on top of it.
	if (!bHubViewApplied)
	{
		bHubViewApplied = true;
		MatchArmRotation = SpringArm->GetRelativeRotation();
	}
	SpringArm->bEnableCameraLag = false;
	SpringArm->SetRelativeRotation(FRotator(HubCameraProfile->Pitch, HubCameraProfile->Yaw, 0.f));
	SpringArm->TargetArmLength = Distance;
	Camera->SetFieldOfView(HubCameraProfile->FieldOfView);
	SetActorLocation(Focus);
	HubRecallWatch->UpdateRecalls(*HubCameraProfile, DeltaSeconds);
}

float AWB_SoccerCamera_Base::GetImageAspect() const
{
	const UCameraComponent* Camera = GetViewCamera();
	if (Camera && !Camera->bConstrainAspectRatio && GEngine && GEngine->GameViewport)
	{
		FVector2D Size;
		GEngine->GameViewport->GetViewportSize(Size);
		if (Size.X > 0.f && Size.Y > 0.f)
		{
			return Size.X / Size.Y;
		}
	}
	// 16:9 before the viewport exists (technical value).
	return Camera ? Camera->AspectRatio : 16.f / 9.f;
}

#include "Camera/WB_SoccerCameraManager_Base.h"

#include "Camera/CameraComponent.h"
#include "Camera/WB_SoccerCamera_Base.h"
#include "Camera/WB_SoccerCameraProfile.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Match/Roster/WB_TeamSpawnPoint.h"

void AWB_SoccerCameraManager_Base::SetUpSharedCamera()
{
	APlayerController* Controller = GetOwningPlayerController();
	if (!Controller || UGameplayStatics::GetPlayerControllerID(Controller) != 0 || SharedCamera)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!SharedCameraClass || !World)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_SoccerCameraManager (%s): no SharedCameraClass: no match camera."), *GetName());
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SharedCamera = World->SpawnActor<AWB_SoccerCamera_Base>(SharedCameraClass, AWB_TeamSpawnPoint::GetKickoffBallLocation(this, -1), FRotator::ZeroRotator, Params);
	if (SharedCamera)
	{
		Controller->SetViewTargetWithBlend(SharedCamera);
	}
}

AWB_SoccerCamera_Base* AWB_SoccerCameraManager_Base::FindSharedCamera(const UObject* WorldContextObject)
{
	const AWB_SoccerCameraManager_Base* Manager = Cast<AWB_SoccerCameraManager_Base>(UGameplayStatics::GetPlayerCameraManager(WorldContextObject, 0));
	return Manager ? Manager->GetSharedCamera() : nullptr;
}

USceneComponent* AWB_SoccerCameraManager_Base::GetSharedCameraView(const UObject* WorldContextObject)
{
	const AWB_SoccerCamera_Base* Camera = FindSharedCamera(WorldContextObject);
	return Camera ? Camera->GetViewCamera() : nullptr;
}

bool AWB_SoccerCameraManager_Base::StartTransitionToSharedCamera(AActor* From)
{
	APlayerController* Controller = GetOwningPlayerController();
	if (!Controller || !SharedCamera)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_SoccerCameraManager (%s): StartTransitionToSharedCamera without a shared camera: the view does not change."), *GetName());
		return false;
	}
	const UWB_SoccerCameraProfile* Profile = SharedCamera->CameraProfile;
	if (!Profile)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_SoccerCameraManager (%s): the shared camera has no CameraProfile: hard cut instead of the transition."), *GetName());
	}
	TransitionFrom = (IsValid(From) && From != SharedCamera && Profile && (Profile->TransitionStartDelay > 0.f || Profile->TransitionDuration > 0.f)) ? From : nullptr;
	TransitionTime = 0.f;
	Controller->SetViewTarget(SharedCamera);
	return true;
}

float AWB_SoccerCameraManager_Base::GetTransitionProgress() const
{
	const UWB_SoccerCameraProfile* Profile = SharedCamera ? SharedCamera->CameraProfile.Get() : nullptr;
	if (!TransitionFrom.IsValid() || !Profile)
	{
		return 1.f;
	}
	const float MoveTime = TransitionTime - Profile->TransitionStartDelay;
	if (Profile->TransitionDuration <= KINDA_SMALL_NUMBER)
	{
		return MoveTime >= 0.f ? 1.f : 0.f;
	}
	return FMath::Clamp(MoveTime / Profile->TransitionDuration, 0.f, 1.f);
}

void AWB_SoccerCameraManager_Base::DoUpdateCamera(float DeltaTime)
{
	Super::DoUpdateCamera(DeltaTime);

	AActor* From = TransitionFrom.Get();
	if (!From)
	{
		return;
	}
	const UWB_SoccerCameraProfile* Profile = SharedCamera ? SharedCamera->CameraProfile.Get() : nullptr;
	TransitionTime += DeltaTime;
	// Another view was set meanwhile, or the transition is over: the view is the plain view target (already in the cache).
	if (!Profile || GetViewTarget() != SharedCamera || TransitionTime >= Profile->TransitionStartDelay + Profile->TransitionDuration)
	{
		TransitionFrom.Reset();
		return;
	}
	FMinimalViewInfo View;
	From->CalcCamera(DeltaTime, View);
	FMinimalViewInfo TargetView = GetCameraCacheView();
	View.BlendViewInfo(TargetView, Profile->GetTransitionAlpha(TransitionTime - Profile->TransitionStartDelay));
	FillCameraCache(View);
}

#include "Camera/WB_SoccerCameraManager_Base.h"

#include "Camera/CameraComponent.h"
#include "Camera/WB_SoccerCamera_Base.h"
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

USceneComponent* AWB_SoccerCameraManager_Base::GetSharedCameraView(const UObject* WorldContextObject)
{
	const AWB_SoccerCameraManager_Base* Manager = Cast<AWB_SoccerCameraManager_Base>(UGameplayStatics::GetPlayerCameraManager(WorldContextObject, 0));
	const AWB_SoccerCamera_Base* Camera = Manager ? Manager->GetSharedCamera() : nullptr;
	return Camera ? Camera->GetViewCamera() : nullptr;
}

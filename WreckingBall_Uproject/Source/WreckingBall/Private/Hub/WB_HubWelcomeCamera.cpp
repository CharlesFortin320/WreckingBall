#include "Hub/WB_HubWelcomeCamera.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AWB_HubWelcomeCamera* AWB_HubWelcomeCamera::FindWelcomeCamera(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AWB_HubWelcomeCamera> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

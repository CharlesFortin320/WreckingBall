#include "Impact/Interface/WB_ImpactSourceInterface.h"

#include "Impact/Profile/WB_PhysicsProfile.h"

UWB_PhysicsProfile* IWB_ImpactSourceInterface::GetProfileOf(UObject* Actor)
{
	return IsValid(Actor) && Actor->GetClass()->ImplementsInterface(UWB_ImpactSourceInterface::StaticClass())
		? Execute_GetPhysicsProfile(Actor)
		: nullptr;
}

#include "Tools/CrateProfile/WB_CrateProfileComponent.h"

#include "Tools/CrateProfile/WB_CrateProfile.h"

UWB_CrateProfileComponent::UWB_CrateProfileComponent()
{
	// Authoring data only: the component is left out of cooked builds.
	bIsEditorOnly = true;
	PrimaryComponentTick.bCanEverTick = false;
}

#include "UI/Loading/WB_LoadingScreenData.h"

#include "UI/Kit/WB_UIPalette.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBLoadingData, Log, All);

const UWB_LoadingScreenData* UWB_LoadingScreenData::GetLoadingScreenData()
{
	const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
	const UWB_LoadingScreenData* Data = Settings ? Settings->LoadingScreen.LoadSynchronous() : nullptr;
	if (!Data)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBLoadingData, Warning, TEXT("No loading screen settings: set Project Settings > Game > Wrecking Ball UI > Loading Screen (DA_LoadingScreen_Default)."));
		}
	}
	return Data;
}

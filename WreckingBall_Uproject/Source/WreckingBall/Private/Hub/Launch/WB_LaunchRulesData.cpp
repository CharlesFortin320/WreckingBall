#include "Hub/Launch/WB_LaunchRulesData.h"

#include "Session/WB_SessionRulesData.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBLaunchRules, Log, All);

const UWB_LaunchRulesData* UWB_LaunchRulesData::GetLaunchRules()
{
	const UWB_SessionDeveloperSettings* Settings = GetDefault<UWB_SessionDeveloperSettings>();
	const UWB_LaunchRulesData* Rules = Settings ? Settings->LaunchRules.LoadSynchronous() : nullptr;
	if (!Rules)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBLaunchRules, Warning, TEXT("No launch rules: set Project Settings > Game > Wrecking Ball Session > Launch Rules (DA_LaunchRules)."));
		}
	}
	return Rules;
}

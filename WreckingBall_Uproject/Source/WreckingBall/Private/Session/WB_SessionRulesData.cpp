#include "Session/WB_SessionRulesData.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBSession, Log, All);

const UWB_SessionRulesData* UWB_SessionRulesData::GetSessionRules()
{
	const UWB_SessionDeveloperSettings* Settings = GetDefault<UWB_SessionDeveloperSettings>();
	const UWB_SessionRulesData* Rules = Settings ? Settings->SessionRules.LoadSynchronous() : nullptr;
	if (!Rules)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBSession, Warning, TEXT("No session rules: set Project Settings > Game > Wrecking Ball Session > Session Rules (DA_SessionRules_Default)."));
		}
	}
	return Rules;
}

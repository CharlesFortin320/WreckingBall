#include "Match/Flow/WB_MatchFlowSettings.h"

#include "Session/WB_SessionRulesData.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBMatchFlow, Log, All);

float UWB_MatchFlowSettings::GetHoldAfterSequence(FGameplayTag Group) const
{
	const float* Found = HoldAfterSequence.Find(Group);
	return Found ? FMath::Max(*Found, 0.f) : 0.f;
}

const UWB_MatchFlowSettings* UWB_MatchFlowSettings::GetMatchFlowSettings()
{
	const UWB_SessionDeveloperSettings* Settings = GetDefault<UWB_SessionDeveloperSettings>();
	const UWB_MatchFlowSettings* Flow = Settings ? Settings->MatchFlow.LoadSynchronous() : nullptr;
	if (!Flow)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBMatchFlow, Warning, TEXT("No match flow settings: set Project Settings > Game > Wrecking Ball Session > Match Flow (DA_MatchFlow_Default)."));
		}
	}
	return Flow;
}

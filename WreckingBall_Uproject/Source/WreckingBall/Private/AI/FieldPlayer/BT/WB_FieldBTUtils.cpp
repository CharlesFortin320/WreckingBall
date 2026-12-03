#include "AI/FieldPlayer/BT/WB_FieldBTUtils.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/FieldPlayer/WB_FieldPlayerAISettings.h"
#include "AI/WB_SoccerAIController_Base.h"
#include "AI/WB_SoccerAIProfile.h"
#include "BehaviorTree/BehaviorTreeComponent.h"

namespace WBFieldBT
{
	AWB_SoccerAIController_Base* GetBot(const UBehaviorTreeComponent& OwnerComp)
	{
		return Cast<AWB_SoccerAIController_Base>(OwnerComp.GetAIOwner());
	}

	const FWB_FieldPlayerAISettings* GetSettings(const UBehaviorTreeComponent& OwnerComp)
	{
		const AWB_SoccerAIController_Base* Bot = GetBot(OwnerComp);
		const UWB_SoccerAIProfile* Profile = Bot ? Bot->GetActiveProfile() : nullptr;
		return Profile ? &Profile->FieldPlayer : nullptr;
	}

	bool ReadSetting(const UBehaviorTreeComponent& OwnerComp, FName SettingName, float& OutValue)
	{
		const FWB_FieldPlayerAISettings* Settings = GetSettings(OwnerComp);
		const FProperty* Property = Settings ? FWB_FieldPlayerAISettings::StaticStruct()->FindPropertyByName(SettingName) : nullptr;
		if (!Property)
		{
			return false;
		}
		const void* Address = Property->ContainerPtrToValuePtr<void>(Settings);
		if (const FFloatProperty* Float = CastField<FFloatProperty>(Property))
		{
			OutValue = Float->GetPropertyValue(Address);
			return true;
		}
		if (const FDoubleProperty* Double = CastField<FDoubleProperty>(Property))
		{
			OutValue = static_cast<float>(Double->GetPropertyValue(Address));
			return true;
		}
		if (const FIntProperty* Int = CastField<FIntProperty>(Property))
		{
			OutValue = static_cast<float>(Int->GetPropertyValue(Address));
			return true;
		}
		return false;
	}

	UWB_AIDebugSubsystem* GetDebug(const UBehaviorTreeComponent& OwnerComp)
	{
		return UWB_AIDebugSubsystem::GetAIDebug(&OwnerComp);
	}
}

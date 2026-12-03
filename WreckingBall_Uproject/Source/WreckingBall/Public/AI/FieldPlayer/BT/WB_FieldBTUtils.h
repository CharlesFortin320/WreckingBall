#pragma once

#include "CoreMinimal.h"

class AWB_SoccerAIController_Base;
class UBehaviorTreeComponent;
class UBlackboardComponent;
class UWB_AIDebugSubsystem;
struct FWB_FieldPlayerAISettings;

/** Helpers shared by the BT nodes of the field AI (devis IA champ). */
namespace WBFieldBT
{
	/** The soccer bot running the tree. */
	WRECKINGBALL_API AWB_SoccerAIController_Base* GetBot(const UBehaviorTreeComponent& OwnerComp);

	/** FieldPlayer section of the profile of the bot. Null without a profile. */
	WRECKINGBALL_API const FWB_FieldPlayerAISettings* GetSettings(const UBehaviorTreeComponent& OwnerComp);

	/** Reads a number of the FieldPlayer section by its name (float or int), e.g. FinishApproachDistance. False when there is no such setting. */
	WRECKINGBALL_API bool ReadSetting(const UBehaviorTreeComponent& OwnerComp, FName SettingName, float& OutValue);

	/** Debug subsystem of the world of the tree. */
	WRECKINGBALL_API UWB_AIDebugSubsystem* GetDebug(const UBehaviorTreeComponent& OwnerComp);
}

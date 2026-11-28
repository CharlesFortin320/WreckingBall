#pragma once

#include "NativeGameplayTags.h"

/**
 * Native Gameplay Tags of the places of a team (devis match 4v4): where a character stands at kickoff, and the field role its place gives
 * (UWB_MatchFormatData). Center / Left / Right are the field places of BP_TeamSpawnPoint; Goalkeeper is the place in front of the own goal
 * (UWB_GoalkeeperSpawnComponent on the goal). A character on the Goalkeeper place is always a bot goalkeeper, never driven by a human.
 */
namespace WBTags
{
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Match_Place);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Match_Place_Center);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Match_Place_Left);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Match_Place_Right);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Match_Place_Goalkeeper);
}

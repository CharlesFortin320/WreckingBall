#pragma once

#include "NativeGameplayTags.h"

/**
 * Native Gameplay Tags of the play session (devis fondations-hub, lot 1).
 * Hub.Phase: phase of the hub, in AWB_HubGameState. Hub.Presence: where a player stands in the hub, in AWB_PlayerState.
 * Input.Block: why the inputs of a local player are blocked (UWB_LocalPlayersSubsystem); several reasons may stack.
 */
namespace WBTags
{
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Phase);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Phase_Welcome);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Phase_Free);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Phase_Launching);

	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Presence);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Presence_Entering);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Presence_Present);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hub_Presence_Leaving);

	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Block);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Block_Station);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Block_Pause);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Block_Entering);
}

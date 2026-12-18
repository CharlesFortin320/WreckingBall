#pragma once

#include "NativeGameplayTags.h"

/**
 * Native Gameplay Tags of the shared camera modes (devis gym-camera-p1, lot 4), read by UWB_CameraModeComponent.
 * Ball: frames the ball and its carrier (match camera). Player1: follows only the character of Player 1.
 * HubLocalPlayers: frames every local player of the machine, P1 first (hub).
 * Bot: follows a chosen character (AI Inspector, camera Selected bot).
 */
namespace WBTags
{
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Mode);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Mode_Ball);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Mode_Player1);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Mode_Bot);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Mode_HubLocalPlayers);
}

#include "Camera/WB_CameraTags.h"

namespace WBTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Mode, "Camera.Mode", "What the shared camera follows.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Mode_Ball, "Camera.Mode.Ball", "Match camera: the ball, and the ball with its carrier when it is held (default).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Mode_Player1, "Camera.Mode.Player1", "Follows only the character of Player 1, with the same walk-direction offset as the carrier. Works without a ball.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Mode_Bot, "Camera.Mode.Bot", "Debug: follows the character set by SetFollowPawn (AI Inspector, camera Selected bot), like Player1.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Mode_HubLocalPlayers, "Camera.Mode.HubLocalPlayers", "Hub camera: frames the local players of this machine and moves back when they spread; P1 always stays framed. Never the ball. Default mode of the hub.");
}

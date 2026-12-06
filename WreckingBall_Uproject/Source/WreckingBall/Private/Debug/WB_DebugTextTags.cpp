#include "Debug/WB_DebugTextTags.h"

namespace WBTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug_Overhead, "Debug.Overhead", "Channels of the debug texts above the characters (UWB_DebugTextSubsystem). Hide one from the AI Inspector or WB.Debug.Overhead.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug_Overhead_AILabel, "Debug.Overhead.AILabel", "AI Inspector labels: bot name, active branch, paused or muted (Labels of the AI Inspector).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug_Overhead_Role, "Debug.Overhead.Role", "Team coordinator: place, role, PRESS, human (bDrawRoleDebug of the AI profile).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug_Overhead_Band, "Debug.Overhead.Band", "Field Layout: band and zone of each character (WB.FieldLayout.Debug, layer Bands and zones).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug_Overhead_Brain, "Debug.Overhead.Brain", "Intent brain of the 3v3 bots: intent, role, filter, Dash check (bDrawDebug of the AI profile).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug_Overhead_Goalkeeper, "Debug.Overhead.Goalkeeper", "Goalkeeper brain: threat, intent or task, shield coverage (bDrawGoalkeeperDebug of the AI profile).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug_Overhead_State, "Debug.Overhead.State", "Player state and holding, invulnerability (debug key of the player state).");
}

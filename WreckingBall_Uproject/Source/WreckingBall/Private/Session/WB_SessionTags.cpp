#include "Session/WB_SessionTags.h"

namespace WBTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase, "Hub.Phase", "Phase of the hub (AWB_HubGameState).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase_Welcome, "Hub.Phase.Welcome", "Welcome screen at game start (studio, Press Start, logo): no character yet, the welcome camera shows the house.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase_Free, "Hub.Phase.Free", "Free hub: players play, arrive and leave, use the stations.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase_Launching, "Hub.Phase.Launching", "A match was proposed: arrivals are locked until the launch ends or is cancelled (H8 details the steps).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence, "Hub.Presence", "Where a player stands in the hub (AWB_PlayerState).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence_Entering, "Hub.Presence.Entering", "Arriving through the front door: announced, then the entry Dash. Inputs blocked.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence_Present, "Hub.Presence.Present", "In the house, controlled by the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence_Leaving, "Hub.Presence.Leaving", "Leaving: the character fades, then is removed.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block, "Input.Block", "Why the inputs of a local player are blocked (UWB_LocalPlayersSubsystem). Several reasons may stack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Station, "Input.Block.Station", "Another local player of the machine uses a station.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Pause, "Input.Block.Pause", "The pause menu of the machine is open.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Entering, "Input.Block.Entering", "The character is entering through the front door.");
}

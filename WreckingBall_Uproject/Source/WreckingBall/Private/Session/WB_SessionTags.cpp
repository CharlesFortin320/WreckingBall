#include "Session/WB_SessionTags.h"

namespace WBTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase, "Hub.Phase", "Phase of the hub (AWB_HubGameState).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase_Welcome, "Hub.Phase.Welcome", "Welcome screen at game start (studio, Press Start, logo): no character yet, the welcome camera shows the house.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase_Free, "Hub.Phase.Free", "Free hub: players play, arrive and leave, use the stations.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Phase_Launching, "Hub.Phase.Launching", "A match was proposed: arrivals are locked until the launch ends or is cancelled (steps: Hub.Launch.Step).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Step, "Hub.Launch.Step", "Step of the match launch (UWB_LaunchFlowComponent). Empty: no launch.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Step_Vote, "Hub.Launch.Step.Vote", "A match was proposed: every human accepts or refuses.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Step_Teams, "Hub.Launch.Step.Teams", "Every player chooses its team, and the teams their color.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Step_Maps, "Hub.Launch.Step.Maps", "Every player chooses a map in its carousel.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Step_Draw, "Hub.Launch.Step.Draw", "The map of the match is drawn among the choices.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Step_Travel, "Hub.Launch.Step.Travel", "The session leaves for the match.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Cancel, "Hub.Launch.Cancel", "Why a match launch was cancelled.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Cancel_Refused, "Hub.Launch.Cancel.Refused", "A player refused the match.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Cancel_NoAnswer, "Hub.Launch.Cancel.NoAnswer", "A player did not answer in time.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Cancel_PlayerLeft, "Hub.Launch.Cancel.PlayerLeft", "The proposer left during the vote, or nobody is left.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Launch_Cancel_Failed, "Hub.Launch.Cancel.Failed", "A setting or the map is missing (see the log).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence, "Hub.Presence", "Where a player stands in the hub (AWB_PlayerState).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence_Entering, "Hub.Presence.Entering", "Arriving through the front door: announced, then the entry Dash. Inputs blocked.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence_Present, "Hub.Presence.Present", "In the house, controlled by the player.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence_Leaving, "Hub.Presence.Leaving", "Leaving: the character fades, then is removed.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hub_Presence_Recalled, "Hub.Presence.Recalled", "Sent back to the center: the character is hidden while its badge slides there. Inputs blocked.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block, "Input.Block", "Why the inputs of a local player are blocked (UWB_LocalPlayersSubsystem). Several reasons may stack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Station, "Input.Block.Station", "Another local player of the machine uses a station.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Pause, "Input.Block.Pause", "The pause menu of the machine is open.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Entering, "Input.Block.Entering", "The character is entering through the front door.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Recall, "Input.Block.Recall", "The character is being sent back to the center of the hub.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Block_Loading, "Input.Block.Loading", "The loading screen shows (travel between the hub and a match). Kept across the map change.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Loading_State, "Loading.State", "Load state of a player on the loading screen (UWB_LoadingScreenSubsystem).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Loading_State_Ready, "Loading.State.Ready", "The map is loaded and the player is ready. Bots are always ready.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Loading_State_Loading, "Loading.State.Loading", "The machine of the player loads the map (with a percentage when known).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Loading_State_Connecting, "Loading.State.Connecting", "The player has not reported yet (travel started, no news).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Loading_State_Dropped, "Loading.State.Dropped", "The player left during the load, or did not arrive in time: a bot replaces him.");
}

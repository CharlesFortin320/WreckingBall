#include "Match/WB_MatchPlaceTags.h"

namespace WBTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Match_Place, "Match.Place", "Place of a character in its team (kickoff position and field role, see the match format DataAsset).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Match_Place_Center, "Match.Place.Center", "Center field place (Place1 of BP_TeamSpawnPoint). Filled first by the humans.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Match_Place_Left, "Match.Place.Left", "Left field place (Place2 of BP_TeamSpawnPoint).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Match_Place_Right, "Match.Place.Right", "Right field place (Place3 of BP_TeamSpawnPoint).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Match_Place_Goalkeeper, "Match.Place.Goalkeeper", "Goalkeeper place, in front of the own goal (UWB_GoalkeeperSpawnComponent). Always a bot goalkeeper, never a human.");
}

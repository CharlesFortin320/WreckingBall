#include "Impact/WB_ImpactTags.h"

namespace WBTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Impact_Type, "Impact.Type", "Kind of impact carried by FWB_ImpactData.ImpactType.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Impact_Type_Contact, "Impact.Type.Contact", "Physics hit: the damage uses the speed along the hit normal.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Impact_Type_PredictiveScan, "Impact.Type.PredictiveScan", "Sweep scan ahead of the kicked ball (KickScan): the damage uses the speed along the hit normal.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Impact_Type_Dash, "Impact.Type.Dash", "Impact of a Dash (ApplyDashImpact): the damage uses the whole speed and the charged Dash damage; a Dash on a character is not a thrown hit.");
}

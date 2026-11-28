#include "Match/Format/WB_MatchFormatData.h"

#include "Match/WB_MatchPlaceTags.h"

EWB_SoccerRole UWB_MatchFormatData::GetStartRoleOfPlace(FGameplayTag Place) const
{
	if (Place.MatchesTagExact(WBTags::Match_Place_Goalkeeper))
	{
		return EWB_SoccerRole::Goalkeeper;
	}
	const FWB_MatchFieldSlot* Slot = FieldSlots.FindByPredicate([&Place](const FWB_MatchFieldSlot& Item) { return Item.Place.MatchesTagExact(Place); });
	return Slot ? Slot->StartRole : EWB_SoccerRole::None;
}

TArray<FGameplayTag> UWB_MatchFormatData::GetTeamPlaces() const
{
	TArray<FGameplayTag> Places;
	for (const FWB_MatchFieldSlot& Slot : FieldSlots)
	{
		Places.Add(Slot.Place);
	}
	if (bHasDedicatedGoalkeeper)
	{
		Places.Add(WBTags::Match_Place_Goalkeeper);
	}
	return Places;
}

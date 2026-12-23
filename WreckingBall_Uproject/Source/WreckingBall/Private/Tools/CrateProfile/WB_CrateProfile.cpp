#include "Tools/CrateProfile/WB_CrateProfile.h"

int32 UWB_CrateProfile::GetProfileRevision() const
{
	uint32 Hash = HashCombine(GetTypeHash(WallMargin), GetTypeHash(MaxFillHeight));
	for (const FVector& Corner : FloorCorners)
	{
		Hash = HashCombine(Hash, GetTypeHash(Corner));
	}
	for (const FVector& Corner : RimCorners)
	{
		Hash = HashCombine(Hash, GetTypeHash(Corner));
	}
	return static_cast<int32>(Hash);
}

#include "Match/FieldLayout/WB_FieldLayoutProfile.h"

FString UWB_FieldLayoutProfile::GetBandLabel(EWB_FieldBand Band) const
{
	switch (Band)
	{
	case EWB_FieldBand::Upper: return UpperBandLabel;
	case EWB_FieldBand::Center: return CenterBandLabel;
	case EWB_FieldBand::Lower: return LowerBandLabel;
	default: return FString();
	}
}

FString UWB_FieldLayoutProfile::GetZoneLabel(EWB_FieldZone Zone) const
{
	switch (Zone)
	{
	case EWB_FieldZone::Allied: return AlliedZoneLabel;
	case EWB_FieldZone::Enemy: return EnemyZoneLabel;
	default: return NeutralZoneLabel;
	}
}

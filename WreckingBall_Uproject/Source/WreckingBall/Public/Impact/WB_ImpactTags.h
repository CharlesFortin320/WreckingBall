#pragma once

#include "NativeGameplayTags.h"

/**
 * Native Gameplay Tags of the impacts (devis nettoyage-doublons, lot D3): kind of impact carried by FWB_ImpactData.ImpactType.
 * Replaces the Blueprint enum E_ImpactType (Contact, PredictiveScan, Dash).
 */
namespace WBTags
{
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Type);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Type_Contact);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Type_PredictiveScan);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Type_Dash);
}

#pragma once

#include "NativeGameplayTags.h"

/**
 * Native Gameplay Tags of the overhead debug texts: each source of text above the characters writes in its own channel (DrawDebugText, Channel).
 * A channel can be hidden from the AI Inspector (Overhead menu), the console (WB.Debug.Overhead) or a debug preset; the texts of one character
 * are stacked in channel order, never on top of each other.
 */
namespace WBTags
{
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug_Overhead);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug_Overhead_AILabel);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug_Overhead_Role);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug_Overhead_Band);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug_Overhead_Brain);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug_Overhead_Goalkeeper);
	WRECKINGBALL_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug_Overhead_State);
}

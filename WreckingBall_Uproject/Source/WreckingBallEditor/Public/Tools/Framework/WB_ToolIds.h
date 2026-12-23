// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

/**
 * Ids of the built-in WB Tools (devis systematisation-wb-tools). One id = one tool: its tab, its entry of the registry (FWB_ToolRegistry),
 * the name its Library gives to FWB_ToolsEditorUtils::Report. The values are the tab ids of the editor layout: never change one.
 */
namespace WBToolIds
{
	inline const FName CreateLevel(TEXT("WBTools_LevelCreator"));
	inline const FName SortLevel(TEXT("WBTools_SortLevel"));
	inline const FName FieldLayout(TEXT("WBTools_FieldLayout"));
	inline const FName Collections(TEXT("WBTools_Collections"));
	inline const FName Retarget(TEXT("WBTools_Retarget"));
	inline const FName GymMode(TEXT("WBTools_Gym"));
	inline const FName DebugKeys(TEXT("WBTools_DebugKeys"));
	inline const FName UIPalette(TEXT("WBTools_UIPalette"));
	inline const FName UICaptures(TEXT("WBTools_UICaptures"));
	inline const FName CrateProfile(TEXT("WBTools_CrateProfile"));
	inline const FName AIInspector(TEXT("WBTools_AIInspector"));
	/** MCP-only tool (no panel): add or remove an interface on a Blueprint. */
	inline const FName BlueprintInterfaces(TEXT("WBTools_BlueprintInterfaces"));
	/** MCP-only tool (no panel): change a function parameter type in place, refresh all the nodes of a Blueprint. */
	inline const FName BlueprintSignatures(TEXT("WBTools_BlueprintSignatures"));
}

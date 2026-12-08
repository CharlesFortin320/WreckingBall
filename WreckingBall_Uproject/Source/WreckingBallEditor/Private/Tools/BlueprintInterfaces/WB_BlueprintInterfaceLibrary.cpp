// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/BlueprintInterfaces/WB_BlueprintInterfaceLibrary.h"

#include "Engine/Blueprint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "UObject/Interface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_BlueprintInterfaceLibrary)

namespace WBBlueprintInterfaces
{
	/** True when Blueprint lists Interface itself (not through its parent). */
	bool HasOwnInterface(const UBlueprint* Blueprint, const UClass* Interface)
	{
		for (const FBPInterfaceDescription& Description : Blueprint->ImplementedInterfaces)
		{
			if (Description.Interface == Interface)
			{
				return true;
			}
		}
		return false;
	}

	/** Error result for a missing Blueprint or a class that is not an interface, else an empty result. */
	FWB_ToolResult CheckInputs(const UBlueprint* Blueprint, const UClass* Interface)
	{
		if (!Blueprint)
		{
			return FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("No Blueprint given."));
		}
		if (!Interface || !Interface->HasAnyClassFlags(CLASS_Interface) || Interface == UInterface::StaticClass())
		{
			return FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("%s is not an interface."), *GetNameSafe(Interface)));
		}
		return FWB_ToolResult();
	}
}

FWB_ToolResult UWB_BlueprintInterfaceLibrary::ImplementInterface(UBlueprint* Blueprint, UClass* Interface)
{
	using namespace WBBlueprintInterfaces;
	FWB_ToolResult Result = CheckInputs(Blueprint, Interface);
	if (Result.Status == EWB_ToolsStatus::Error)
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintInterfaces, Result);
		return Result;
	}
	if (HasOwnInterface(Blueprint, Interface))
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Neutral, FString::Printf(TEXT("%s already implements %s."), *Blueprint->GetName(), *Interface->GetName()));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintInterfaces, Result);
		return Result;
	}

	bool bAdded = false;
	{
		const FScopedToolTransaction Transaction(WBToolIds::BlueprintInterfaces, NSLOCTEXT("WBBlueprintInterfaces", "Implement", "Implement Interface"));
		Blueprint->Modify();
		bAdded = FBlueprintEditorUtils::ImplementNewInterface(Blueprint, Interface->GetClassPathName());
	}
	if (!bAdded)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("%s could not implement %s (a function of the same name may already exist: rename it)."), *Blueprint->GetName(), *Interface->GetName()));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintInterfaces, Result);
		return Result;
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("%s implements %s. Fill its functions, then save the Blueprint."), *Blueprint->GetName(), *Interface->GetName()));
	Result.AddInfo(Blueprint->GetPathName(), FSoftObjectPath(Blueprint));
	FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintInterfaces, Result);
	return Result;
}

FWB_ToolResult UWB_BlueprintInterfaceLibrary::RemoveInterface(UBlueprint* Blueprint, UClass* Interface, bool bKeepFunctions)
{
	using namespace WBBlueprintInterfaces;
	FWB_ToolResult Result = CheckInputs(Blueprint, Interface);
	if (Result.Status == EWB_ToolsStatus::Error)
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintInterfaces, Result);
		return Result;
	}
	if (!HasOwnInterface(Blueprint, Interface))
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Neutral, FString::Printf(TEXT("%s does not implement %s itself."), *Blueprint->GetName(), *Interface->GetName()));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintInterfaces, Result);
		return Result;
	}

	{
		const FScopedToolTransaction Transaction(WBToolIds::BlueprintInterfaces, NSLOCTEXT("WBBlueprintInterfaces", "Remove", "Remove Interface"));
		Blueprint->Modify();
		FBlueprintEditorUtils::RemoveInterface(Blueprint, Interface->GetClassPathName(), bKeepFunctions);
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("%s no longer implements %s (%s). Save the Blueprint."),
		*Blueprint->GetName(), *Interface->GetName(), bKeepFunctions ? TEXT("functions kept") : TEXT("functions deleted")));
	Result.AddInfo(Blueprint->GetPathName(), FSoftObjectPath(Blueprint));
	FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintInterfaces, Result);
	return Result;
}

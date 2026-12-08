// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/BlueprintSignatures/WB_BlueprintSignatureLibrary.h"

#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "K2Node_EditablePinBase.h"
#include "K2Node_FunctionEntry.h"
#include "NodeDependingOnEnumInterface.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_BlueprintSignatureLibrary)

FWB_ToolResult UWB_BlueprintSignatureLibrary::SetFunctionParamType(UBlueprint* Blueprint, FName FunctionName, FName ParamName, UScriptStruct* NewStruct)
{
	FWB_ToolResult Result;
	if (!Blueprint || !NewStruct)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("No Blueprint or no struct given."));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
		return Result;
	}

	TArray<UEdGraph*> Graphs;
	Blueprint->GetAllGraphs(Graphs);
	UEdGraph* const* Found = Graphs.FindByPredicate([FunctionName](const UEdGraph* Graph) { return Graph && Graph->GetFName() == FunctionName; });
	if (!Found)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("%s has no graph named %s."), *Blueprint->GetName(), *FunctionName.ToString()));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
		return Result;
	}

	int32 Changed = 0;
	{
		const FScopedToolTransaction Transaction(WBToolIds::BlueprintSignatures, NSLOCTEXT("WBBlueprintSignatures", "SetParamType", "Set Function Param Type"));
		Blueprint->Modify();
		// Entry and return nodes of the graph (a function can have several return nodes): each one holds its own copy of the parameter.
		for (UEdGraphNode* Node : (*Found)->Nodes)
		{
			UK2Node_EditablePinBase* EditableNode = Cast<UK2Node_EditablePinBase>(Node);
			if (!EditableNode)
			{
				continue;
			}
			bool bNodeChanged = false;
			for (const TSharedPtr<FUserPinInfo>& PinInfo : EditableNode->UserDefinedPins)
			{
				if (PinInfo.IsValid() && PinInfo->PinName == ParamName)
				{
					if (!bNodeChanged)
					{
						EditableNode->Modify();
					}
					PinInfo->PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
					PinInfo->PinType.PinSubCategory = NAME_None;
					PinInfo->PinType.PinSubCategoryObject = NewStruct;
					bNodeChanged = true;
				}
			}
			if (bNodeChanged)
			{
				EditableNode->ReconstructNode();
				++Changed;
			}
		}
		if (Changed > 0)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
		}
	}

	if (Changed == 0)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("%s.%s has no parameter named %s."), *Blueprint->GetName(), *FunctionName.ToString(), *ParamName.ToString()));
	}
	else
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("%s.%s: %s is now %s (%d node(s)). Run RefreshAllNodes on the callers, then save."),
			*Blueprint->GetName(), *FunctionName.ToString(), *ParamName.ToString(), *NewStruct->GetName(), Changed));
		Result.AddInfo(Blueprint->GetPathName(), FSoftObjectPath(Blueprint));
	}
	FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
	return Result;
}

FWB_ToolResult UWB_BlueprintSignatureLibrary::RefreshAllNodes(UBlueprint* Blueprint)
{
	FWB_ToolResult Result;
	if (!Blueprint)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("No Blueprint given."));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
		return Result;
	}
	{
		const FScopedToolTransaction Transaction(WBToolIds::BlueprintSignatures, NSLOCTEXT("WBBlueprintSignatures", "Refresh", "Refresh All Nodes"));
		Blueprint->Modify();
		FBlueprintEditorUtils::RefreshAllNodes(Blueprint);
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	const bool bError = Blueprint->Status == BS_Error;
	Result = FWB_ToolResult::Make(bError ? EWB_ToolsStatus::Warning : EWB_ToolsStatus::Success,
		FString::Printf(TEXT("%s: all nodes refreshed, compile %s. Save the Blueprint."), *Blueprint->GetName(), bError ? TEXT("has errors (see the Compiler Results)") : TEXT("OK")));
	Result.AddInfo(Blueprint->GetPathName(), FSoftObjectPath(Blueprint));
	FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
	return Result;
}

namespace WBBlueprintSignatures
{
	/** Retypes a pin type that uses OldEnum (also as a container value). Returns true when it changed. */
	static bool RetypeEnum(FEdGraphPinType& PinType, const UEnum* OldEnum, UEnum* NewEnum)
	{
		bool bChanged = false;
		if (PinType.PinSubCategoryObject == OldEnum)
		{
			PinType.PinSubCategoryObject = NewEnum;
			bChanged = true;
		}
		if (PinType.PinValueType.TerminalSubCategoryObject == OldEnum)
		{
			PinType.PinValueType.TerminalSubCategoryObject = NewEnum;
			bChanged = true;
		}
		return bChanged;
	}

	/** Renames an enum value stored as text (pin default, variable default) through the old -> new name map. */
	static bool RemapValue(FString& Value, const TMap<FString, FString>& NameMap)
	{
		if (const FString* NewValue = NameMap.Find(Value))
		{
			Value = *NewValue;
			return true;
		}
		return false;
	}
}

FWB_ToolResult UWB_BlueprintSignatureLibrary::ReplaceEnum(UBlueprint* Blueprint, UEnum* OldEnum, UEnum* NewEnum)
{
	using namespace WBBlueprintSignatures;
	FWB_ToolResult Result;
	if (!Blueprint || !OldEnum || !NewEnum || OldEnum == NewEnum)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("Give a Blueprint and two different enums."));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
		return Result;
	}

	// Old value name -> new value name, matched by display name (the internal order of a Blueprint enum can differ from its display order).
	TMap<FString, FString> NameMap;
	TArray<FString> Missing;
	const int32 OldCount = OldEnum->ContainsExistingMax() ? OldEnum->NumEnums() - 1 : OldEnum->NumEnums();
	const int32 NewCount = NewEnum->ContainsExistingMax() ? NewEnum->NumEnums() - 1 : NewEnum->NumEnums();
	for (int32 OldIndex = 0; OldIndex < OldCount; ++OldIndex)
	{
		const FString Display = OldEnum->GetDisplayNameTextByIndex(OldIndex).ToString();
		int32 Match = INDEX_NONE;
		for (int32 NewIndex = 0; NewIndex < NewCount; ++NewIndex)
		{
			if (NewEnum->GetDisplayNameTextByIndex(NewIndex).ToString() == Display)
			{
				Match = NewIndex;
				break;
			}
		}
		if (Match == INDEX_NONE)
		{
			Missing.Add(Display);
			continue;
		}
		NameMap.Add(OldEnum->GetNameStringByIndex(OldIndex), NewEnum->GetNameStringByIndex(Match));
	}
	if (Missing.Num() > 0)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("%s has no value named %s: nothing changed."), *NewEnum->GetName(), *FString::Join(Missing, TEXT(", "))));
		FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
		return Result;
	}

	int32 Variables = 0;
	int32 Pins = 0;
	int32 EnumNodes = 0;
	{
		const FScopedToolTransaction Transaction(WBToolIds::BlueprintSignatures, NSLOCTEXT("WBBlueprintSignatures", "ReplaceEnum", "Replace Enum"));
		Blueprint->Modify();

		for (FBPVariableDescription& Variable : Blueprint->NewVariables)
		{
			if (RetypeEnum(Variable.VarType, OldEnum, NewEnum))
			{
				RemapValue(Variable.DefaultValue, NameMap);
				++Variables;
			}
		}

		TArray<UEdGraph*> Graphs;
		Blueprint->GetAllGraphs(Graphs);
		for (UEdGraph* Graph : Graphs)
		{
			if (!Graph)
			{
				continue;
			}
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (!Node)
				{
					continue;
				}
				Node->Modify();
				if (UK2Node_FunctionEntry* Entry = Cast<UK2Node_FunctionEntry>(Node))
				{
					for (FBPVariableDescription& Local : Entry->LocalVariables)
					{
						if (RetypeEnum(Local.VarType, OldEnum, NewEnum))
						{
							RemapValue(Local.DefaultValue, NameMap);
							++Variables;
						}
					}
				}
				if (UK2Node_EditablePinBase* Editable = Cast<UK2Node_EditablePinBase>(Node))
				{
					for (const TSharedPtr<FUserPinInfo>& PinInfo : Editable->UserDefinedPins)
					{
						if (PinInfo.IsValid() && RetypeEnum(PinInfo->PinType, OldEnum, NewEnum))
						{
							RemapValue(PinInfo->PinDefaultValue, NameMap);
						}
					}
				}
				for (UEdGraphPin* Pin : Node->Pins)
				{
					if (Pin && RetypeEnum(Pin->PinType, OldEnum, NewEnum))
					{
						RemapValue(Pin->DefaultValue, NameMap);
						RemapValue(Pin->AutogeneratedDefaultValue, NameMap);
						++Pins;
					}
				}
				// Switch, Select, literals...: their value pins are named after the enum values. Rename them first so ReloadEnum keeps the links.
				INodeDependingOnEnumInterface* EnumNode = Cast<INodeDependingOnEnumInterface>(Node);
				if (EnumNode && EnumNode->GetEnum() == OldEnum)
				{
					for (UEdGraphPin* Pin : Node->Pins)
					{
						if (const FString* NewName = Pin ? NameMap.Find(Pin->PinName.ToString()) : nullptr)
						{
							Pin->PinName = FName(**NewName);
						}
					}
					EnumNode->ReloadEnum(NewEnum);
					++EnumNodes;
				}
			}
		}
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
		FBlueprintEditorUtils::RefreshAllNodes(Blueprint);
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	const bool bError = Blueprint->Status == BS_Error;

	Result = FWB_ToolResult::Make(bError ? EWB_ToolsStatus::Warning : EWB_ToolsStatus::Success,
		FString::Printf(TEXT("%s: %s -> %s (%d variable(s), %d pin(s), %d enum node(s)), compile %s. Save the Blueprint."),
			*Blueprint->GetName(), *OldEnum->GetName(), *NewEnum->GetName(), Variables, Pins, EnumNodes,
			bError ? TEXT("has errors (see the Compiler Results)") : TEXT("OK")));
	Result.AddInfo(Blueprint->GetPathName(), FSoftObjectPath(Blueprint));
	FWB_ToolsEditorUtils::Report(WBToolIds::BlueprintSignatures, Result);
	return Result;
}

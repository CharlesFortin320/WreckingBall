// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/BlueprintSignatures/WB_BlueprintSignatureLibrary.h"

#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "K2Node_EditablePinBase.h"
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

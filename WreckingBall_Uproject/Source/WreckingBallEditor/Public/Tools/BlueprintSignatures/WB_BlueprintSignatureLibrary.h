// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/Framework/WB_ToolResult.h"

#include "WB_BlueprintSignatureLibrary.generated.h"

class UBlueprint;
class UScriptStruct;
class UEnum;

/**
 * Changes the signature of Blueprint functions in place, which the MCP Blueprint tools cannot do without breaking the links and the calls
 * (devis nettoyage-doublons, lot D3: STR_ImpactData replaced by FWB_ImpactData). Called by the WB_ContentToolset tools.
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_BlueprintSignatureLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Changes the type of a parameter of a Blueprint function, event dispatcher or Blueprint interface function to a struct,
	 * as the Details panel does: the input (function entry) or output (return node) named ParamName, in the graph named FunctionName.
	 * The links of the parameter are kept. Then run RefreshAllNodes on this Blueprint and on those that call or override the function.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Blueprint Signatures")
	static FWB_ToolResult SetFunctionParamType(UBlueprint* Blueprint, FName FunctionName, FName ParamName, UScriptStruct* NewStruct);

	/** Rebuilds every node of Blueprint from its current definition (Refresh All Nodes), then compiles it. Links whose pin names still exist are kept. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Blueprint Signatures")
	static FWB_ToolResult RefreshAllNodes(UBlueprint* Blueprint);

	/**
	 * Replaces OldEnum with NewEnum everywhere in Blueprint: member and local variables, function, event and dispatcher parameters,
	 * every pin typed with OldEnum, and the nodes built on the enum (Switch, Select, literals...). Values are matched by display name,
	 * never by index; pin default values and the case pins of the Switch nodes are renamed, so their links are kept.
	 * Fails without changing anything when a value of OldEnum has no value of the same display name in NewEnum. Then refreshes and compiles.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Blueprint Signatures")
	static FWB_ToolResult ReplaceEnum(UBlueprint* Blueprint, UEnum* OldEnum, UEnum* NewEnum);
};

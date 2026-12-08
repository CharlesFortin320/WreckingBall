// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/Framework/WB_ToolResult.h"

#include "WB_BlueprintInterfaceLibrary.generated.h"

class UBlueprint;

/**
 * Adds or removes an interface on a Blueprint (Class Settings > Interfaces), which the MCP Blueprint tools cannot do
 * (devis nettoyage-doublons, lot D2: BPI_* replaced by C++ interfaces). Called by the WB_ContentToolset tools.
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_BlueprintInterfaceLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Makes Blueprint implement Interface (C++ or Blueprint interface). Its functions with outputs get a function graph to fill;
	 * the others are events to add. The Blueprint is compiled; save it after.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Blueprint Interfaces")
	static FWB_ToolResult ImplementInterface(UBlueprint* Blueprint, UClass* Interface);

	/**
	 * Removes Interface from Blueprint. bKeepFunctions true: its implemented graphs stay as ordinary functions (rename them before
	 * implementing an interface with the same function names); false: they are deleted. The Blueprint is compiled; save it after.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Blueprint Interfaces")
	static FWB_ToolResult RemoveInterface(UBlueprint* Blueprint, UClass* Interface, bool bKeepFunctions);
};

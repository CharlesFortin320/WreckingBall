// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/Framework/WB_ToolResult.h"

#include "WB_AIBuilderLibrary.generated.h"

/** Result of a build of the field player AI assets. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_AIBuildReport
{
	GENERATED_BODY()

	/** Common result: Success when every asset was built and saved, Error otherwise; the errors are its messages. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Builder")
	FWB_ToolResult Result;

	/** Assets written (Blackboard, then the trees). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Builder")
	TArray<FString> Assets;

	/** Number of graph nodes created (composites, tasks, decorators, services). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Builder")
	int32 NodeCount = 0;
};

/**
 * Builds the Blackboard and the Behavior Trees of the field player AI (devis IA champ) from their description (Project Settings > Editor > WB Tools >
 * AI Builder, Config/WBTools/FieldPlayerAI.json): same branches, same order, same key names as the whiteboard. A tree is rebuilt from scratch at each run;
 * edit the description, not the asset. The MCP tools of the editor cannot add Behavior Tree nodes: this tool does.
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_AIBuilderLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Builds BB_FieldPlayer, BT_Lancer and BT_FieldPlayer from the description, then saves them. Close their editors first (they are closed if open). */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Builder")
	static FWB_AIBuildReport BuildFieldPlayerAI();
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Match/FieldLayout/WB_FieldLayoutTypes.h"

#include "WB_FieldLayoutLibrary.generated.h"

class AWB_FieldLayout;

/** State of the field layout of the open map, after an action of WB Tools > Level > Field Layout. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_FieldLayoutReport
{
	GENERATED_BODY()

	/** The field layout of the map. None when the map has none. */
	UPROPERTY(BlueprintReadOnly, Category = "WB Tools|Field Layout")
	TObjectPtr<AWB_FieldLayout> Layout = nullptr;

	/** Level that holds the layout (its sub-level name). */
	UPROPERTY(BlueprintReadOnly, Category = "WB Tools|Field Layout")
	FString LevelName;

	/** Problems found by the validation (empty when the layout is fine or missing). */
	UPROPERTY(BlueprintReadOnly, Category = "WB Tools|Field Layout")
	TArray<FWB_FieldLayoutIssue> Issues;

	/** Number of errors in Issues. */
	UPROPERTY(BlueprintReadOnly, Category = "WB Tools|Field Layout")
	int32 NumErrors = 0;

	/** Number of warnings in Issues. */
	UPROPERTY(BlueprintReadOnly, Category = "WB Tools|Field Layout")
	int32 NumWarnings = 0;

	/** What the action did, or why it refused (one line each). */
	UPROPERTY(BlueprintReadOnly, Category = "WB Tools|Field Layout")
	TArray<FString> Messages;

	/** True when the in-game debug (WB.FieldLayout.Debug) is on. */
	UPROPERTY(BlueprintReadOnly, Category = "WB Tools|Field Layout")
	bool bDebugEnabled = false;
};

/**
 * Logic of WB Tools > Level > Field Layout (devis field-layout, lot 5), shared by the panel and the MCP toolset.
 * Works on the map open in the editor (never during Play In Editor).
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_FieldLayoutLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Finds the field layout of the open map and validates it. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport GetFieldLayoutState();

	/**
	 * Finds the field layout of the open map (persistent level and loaded sub-levels), or creates it: class from Project Settings > Editor >
	 * WB Tools > Field Layout, label FieldLayout, in the Outliner folder and sub-level given by the Sort Level rules.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport FindOrCreateFieldLayout();

	/**
	 * Writes the default layout: actor between the two goals, Upper exactly toward the top of the screen (camera yaw), bands in equal thirds of the
	 * field width, one zone box per half with a neutral space (DefaultNeutralWidthRatio). The field limits come from the old team zones
	 * (BP_TeamZone) when the map has some, else from the play area volumes (Field Limit Classes), else from the NavMesh bounds. Can be undone.
	 * @param bOverwrite Must be true when the map already had a field layout: its splines and boxes are replaced.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport GenerateDefaultLayout(bool bOverwrite);

	/** Turns the in-game debug on or off (console variable WB.FieldLayout.Debug): band ribbons on the floor, band and zone above every character. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Field Layout")
	static FWB_FieldLayoutReport SetDebugEnabled(bool bEnabled);

	/** Selects Actor in the level editor and moves the camera to it (a click on a problem of the panel). */
	static void SelectActor(AActor* Actor);

	/** Validates the field layout each time a map is opened in the editor: problems go to the Map Check log, with a notification. */
	static void RegisterMapOpenValidation();
	static void UnregisterMapOpenValidation();
};

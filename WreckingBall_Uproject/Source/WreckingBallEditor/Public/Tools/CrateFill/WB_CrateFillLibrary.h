// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/CrateFill/WB_CrateFillTypes.h"
#include "Tools/Framework/WB_ToolResult.h"

#include "WB_CrateFillLibrary.generated.h"

class UWB_CrateFillRecipe;
class UWB_CrateFillSettings;

/**
 * Result of a crate fill generation (devis remplissage-caisses, lot 2): the counts, the causes of the refusals, the bed collision and every
 * generated object, in the frame of the crate profile component. The same profile, recipe and seed give the same report.
 */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_CrateFillReport
{
	GENERATED_BODY()

	/** Common result: Success for a full fill, Warning for a partial fill (with the deficit), Error when nothing was generated. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FWB_ToolResult Result;

	/** Crate filled: the preview actor of the crate Blueprint, or a placed crate. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Crate;

	/** Recipe used. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Recipe;

	/** Crate profile used, and its revision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Profile;

	/** Revision of the crate profile (UWB_CrateProfile::GetProfileRevision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 ProfileRevision = 0;

	/** Seed used. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 Seed = 0;

	/** Height of the bed above the floor (recipe value capped by the maximum fill height of the profile, cm). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	float BedHeight = 0.f;

	/** Static instances of the bed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 BedInstances = 0;

	/** Grid points of the bed left empty because no product fitted inside the walls there. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 BedLeftOut = 0;

	/** Free objects asked by the recipe. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreeRequested = 0;

	/** Free objects aimed for: the request capped by Max Free Objects of the crate fill settings. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreeTarget = 0;

	/** Free objects placed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreePlaced = 0;

	/** Free objects refused after every try (FreeTarget - FreePlaced). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreeRefused = 0;

	/** Refused tries of the free layer, by cause ("no room under the maximum fill height: 12"...). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	TArray<FString> RefusalCauses;

	/** The eight corners of the bed collision: the profile volume cut at the bed height (floor corners, then top corners), in the frame of the crate profile component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	TArray<FVector> BedCollisionCorners;

	/** Static instances of the bed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	TArray<FWB_CrateFillPlacement> Bed;

	/** Free physics objects, in the order they were placed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	TArray<FWB_CrateFillPlacement> FreeObjects;
};

/**
 * Generator of WB Tools > Content > Crate Profile (devis remplissage-caisses, lot 2): builds a crate fill from the crate profile and a recipe,
 * and shows it as a preview on the crate (in its Blueprint viewport, or on a placed crate). The preview is made of transient components: it is
 * never saved and changes no asset. The panel and the MCP tools (WB_ContentToolset) use this logic.
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_CrateFillLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Generates a fill and shows it on the crate, in place of the previous preview. Writes nothing to disk: the same inputs give the same fill.
	 * @param Target A crate Blueprint (its editor opens, the preview goes in its viewport) or a placed crate.
	 * @param Recipe Products, orientation, bed and free layer.
	 * @param Settings Crate fill settings: the cap of free objects.
	 * @param Seed Seed of the draw; -1 uses the seed of the recipe.
	 * @param bShowBedCollision Draws the outline of the bed collision.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillReport GenerateCrateFillPreview(UObject* Target, UWB_CrateFillRecipe* Recipe, UWB_CrateFillSettings* Settings, int32 Seed = -1,
		bool bShowBedCollision = true);

	/** Removes the preview of the crate (Blueprint viewport or placed crate). */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_ToolResult ClearCrateFillPreview(UObject* Target);

	/** Last report generated on the crate, while its preview is still shown; an empty report (Neutral) otherwise. Reports nothing. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillReport GetCrateFillPreview(UObject* Target);

	/** Writes a seed into a recipe (undoable), to keep the arrangement found. Save the recipe after. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_ToolResult SetCrateFillRecipeSeed(UWB_CrateFillRecipe* Recipe, int32 Seed);

	/** Correction to make on a recipe, empty when every product can be used (allowed physics profile, static mesh, simple collision). */
	static FString GetRecipeDiagnostic(const UWB_CrateFillRecipe* Recipe);
};

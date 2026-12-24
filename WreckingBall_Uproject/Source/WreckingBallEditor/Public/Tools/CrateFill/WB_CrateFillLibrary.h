// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/CrateFill/WB_CrateFillTypes.h"
#include "Tools/Framework/WB_ToolResult.h"

#include "WB_CrateFillLibrary.generated.h"

class UWB_CrateFillComposition;
class UWB_CrateFillRecipe;
class UWB_CrateFillSettings;
class UWB_CrateProfile;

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

	/** Crate fill settings used. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Settings;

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

/** Composition shown by one crate (devis remplissage-caisses, lot 3), and where it comes from. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_CrateFillAssignment
{
	GENERATED_BODY()

	/** Child Actor component of the crate in its group (Crate_01...); None for a crate on its own. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FName Crate;

	/** Crate Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath CrateBlueprint;

	/** Composition shown; empty when the crate shows no fill. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Composition;

	/** Where the composition comes from: Crate Blueprint, Placed crate, Group Blueprint or Level. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FString Source;

	/** True when the composition is an override at the level of the target: Clear Override gives the inherited one back. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	bool bOverride = false;

	/** Correction to make (composition made for another profile, profile changed, product changed, missing component); empty when valid. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FString Diagnostic;

	/** Outcome of the crate (lot 4): Success for a full fill, Warning for a partial fill or a point to check, Error when it cannot be shown, Neutral without fill. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	EWB_ToolsStatus Status = EWB_ToolsStatus::Neutral;

	/** Outcome in a word: Full, Partial, Failed or No fill. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FString Outcome;

	/** Points to check that do not block the crate (partial fill, no crate fill settings, tilted pose, counts unknown). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	TArray<FString> Warnings;

	/** Static instances of the bed of the composition. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 BedInstances = 0;

	/** Free objects asked by the recipe of the composition; -1 when the composition was saved before lot 4. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreeRequested = -1;

	/** Free objects aimed for (the request capped by the crate fill settings); -1 when unknown. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreeTarget = -1;

	/** Free objects placed in the composition. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreePlaced = 0;

	/** Free objects refused (FreeTarget - FreePlaced); -1 when unknown. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	int32 FreeRefused = -1;

	/** Refused tries of the free layer, by cause, when the composition was made. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	TArray<FString> RefusalCauses;

	/** Crate fill settings of the crate in game (tip angle, impact threshold); empty when missing. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Settings;

	/** Tilt of the fill from the vertical in this pose (placed, or assembled in the group), in degrees. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	float TiltAngle = 0.f;
};

/** Compositions of a crate or of the crates of a group (devis remplissage-caisses, lot 3). */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_CrateFillAssignmentState
{
	GENERATED_BODY()

	/** Common result. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FWB_ToolResult Result;

	/** Target read: a crate Blueprint, a placed crate, a group Blueprint or a placed group. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Target;

	/** True when the target is a group of crates (Child Actor components). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	bool bGroup = false;

	/** True when the target is placed in a level (its overrides are level overrides). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	bool bPlaced = false;

	/** One line per crate. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	TArray<FWB_CrateFillAssignment> Crates;

	/** Composition saved or overwritten by the last action, if any. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Fill")
	FSoftObjectPath Composition;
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

	/**
	 * Saves the preview shown on the crate as a new composition (DA_CrateFillComposition_<Name> in the composition folder), and writes it to
	 * disk. Refused when the name is taken: overwrite it instead. Creating the asset cannot be undone.
	 * @param Target The crate Blueprint or placed crate that shows the preview.
	 * @param Name Name of the variant (the prefix is added when missing).
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState SaveCrateFillComposition(UObject* Target, const FString& Name);

	/** Replaces a saved composition by the preview shown on the crate (undoable, then written to disk). Every crate that shows it follows. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState OverwriteCrateFillComposition(UObject* Target, UWB_CrateFillComposition* Composition);

	/**
	 * Assigns a composition (undoable). A crate Blueprint gets its default; a placed crate an override; a group Blueprint an override of one
	 * crate (assembly); a placed group a level override of one crate. Adds the Crate Fill (Group) component when missing. An incompatible
	 * composition is refused and the current one stays. Save the Blueprint or the level after.
	 * @param Crate Child Actor component of the crate in a group (Crate_01...); None for a crate.
	 * @param Composition Composition to show; None shows no fill.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState AssignCrateFillComposition(UObject* Target, FName Crate, UWB_CrateFillComposition* Composition);

	/** Removes the override of a crate at the level of the target (placed crate, group Blueprint or placed group): it shows the inherited composition again (undoable). */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState ClearCrateFillOverride(UObject* Target, FName Crate);

	/** Compositions of the crate or of every crate of the group, their source and their diagnostic. Reports nothing. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState GetCrateFillAssignments(UObject* Target);

	/**
	 * Report of a crate or of every crate of a group (lot 4), and reports it: per crate the outcome (full, partial, failed), the counts of the
	 * bed and of the free layer, the refusal causes, the compatibility and the points to check in this pose. Changes nothing.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState ValidateCrateFill(UObject* Target);

	/**
	 * Fills one crate in one call (lot 4), with the same logic as the panel: generates on the crate, saves the composition (new, or overwrites
	 * it when bOverwrite), removes the preview and assigns the composition to the crate of the target. Running it again with the same inputs
	 * gives the same fill and no duplicate; only the fill of that crate changes. Overwriting and assigning are undoable; creating the asset is not.
	 * @param Target Crate Blueprint, placed crate, group Blueprint or placed group.
	 * @param Crate Child Actor component of the crate in a group (Crate_01...); None for a crate.
	 * @param Name Name of the composition; the prefix is added when missing.
	 * @param bOverwrite True: an existing composition of that name is replaced (every crate that shows it follows). False: refused when it exists.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState FillCrate(UObject* Target, FName Crate, UWB_CrateFillRecipe* Recipe, UWB_CrateFillSettings* Settings, int32 Seed,
		const FString& Name, bool bOverwrite);

	/** True when the Blueprint holds crates in Child Actor components (a group such as BP_GRP_SuperMarket_Shelve_B_Square_01). */
	static bool IsCrateGroup(const UBlueprint* Blueprint);

	/** Correction to make before a crate with this profile can show the composition; empty when it can (or when Composition is null). */
	static FString GetCompositionDiagnostic(const UWB_CrateFillComposition* Composition, const UWB_CrateProfile* CrateProfile);

	/** Correction to make on a recipe, empty when every product can be used (allowed physics profile, static mesh, simple collision). */
	static FString GetRecipeDiagnostic(const UWB_CrateFillRecipe* Recipe);
};

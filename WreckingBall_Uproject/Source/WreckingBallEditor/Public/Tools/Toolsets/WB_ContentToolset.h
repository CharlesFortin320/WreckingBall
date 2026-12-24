// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Tools/BlueprintInterfaces/WB_BlueprintInterfaceLibrary.h"
#include "Tools/Capture/WB_CaptureLibrary.h"
#include "Tools/BlueprintSignatures/WB_BlueprintSignatureLibrary.h"
#include "Tools/Collections/WB_CollectionsLibrary.h"
#include "Tools/CrateFill/WB_CrateFillLibrary.h"
#include "Tools/CrateProfile/WB_CrateProfileLibrary.h"
#include "Tools/DebugKeys/WB_DebugKeysLibrary.h"
#include "ToolsetRegistry/ToolsetDefinition.h"

#include "WB_ContentToolset.generated.h"

/**
 * WB Tools of the project content for the MCP agent (devis systematisation-wb-tools): collection tags and local collections, debug keys and
 * WB.* commands, the WB Tools Python scripts (Content/Python/WBTools), the same tools as the WB Tools > Content and Debug menus, and the
 * interfaces, the function signatures and the enums of a Blueprint (no menu entry: the MCP Blueprint tools cannot do it).
 */
UCLASS(BlueprintType, Hidden)
class UWB_ContentToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/** Collection tags written on an asset itself (Blueprint or Data Asset), without the inherited ones. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static FGameplayTagContainer GetCollectionTags(UObject* Asset);

	/**
	 * Writes the collection tags (Collection.*) of a Blueprint or Data Asset; several allowed, empty removes them. Save the asset after.
	 * Tag every new Data Asset class (PDA) this way, or with meta WBCollection on a C++ class, then run UpdateCollections.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static bool SetCollectionTags(UObject* Asset, const FGameplayTagContainer& Tags);

	/** Lists what UpdateCollections would change in the local collections of this editor. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static FWB_CollectionsReport PreviewCollections();

	/** Builds the local collections of this editor from the collection tags (checked master tags only). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Collections")
	static FWB_CollectionsReport UpdateCollections();

	/** Scans the project for keyboard event nodes of Blueprints and WB.* console commands, with descriptions and conflicts. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug Keys")
	static TArray<FWB_DebugKeyEntry> GetDebugKeys();

	/**
	 * Writes the description of a debug key in the comment of its Blueprint node. Save the Blueprint after.
	 * @param Asset Blueprint package of the entry (GetDebugKeys).
	 * @param NodeGuid Node of the entry (GetDebugKeys).
	 * @param Description One line that says what the key does.
	 * @return Success, or Error with the reason (node not found: call GetDebugKeys again).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Debug Keys")
	static FWB_ToolResult SetDebugKeyDescription(const FString& Asset, FGuid NodeGuid, const FString& Description);

	/**
	 * Runs one of the project's WB Tools Python scripts in the editor (Content/Python/WBTools/<ScriptName>), for the steps that need the
	 * open editor (moving actors between levels...). Only the files of that folder can run.
	 * @param ScriptName File name in Content/Python/WBTools, e.g. build_level_template.py.
	 * @return True when the script was found and started (its log lines are in the Output Log).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Scripts")
	static bool RunWBToolsScript(const FString& ScriptName);

	/**
	 * Makes a Blueprint implement an interface (C++ like WB_ImpactSourceInterface, or Blueprint), as Class Settings > Interfaces does.
	 * Its functions with outputs get a function graph to fill (write_graph_dsl); the others are events. Save the Blueprint after.
	 * @param Blueprint The Blueprint asset.
	 * @param Interface The interface class, e.g. /Script/WreckingBall.WB_ImpactSourceInterface.
	 * @return Success, Neutral when it is already implemented, or Error (e.g. a function with the same name exists: rename or remove it first).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Blueprint Interfaces")
	static FWB_ToolResult ImplementInterface(UBlueprint* Blueprint, UClass* Interface);

	/**
	 * Removes an interface from a Blueprint (the ones it lists itself, not those of its parent). Save the Blueprint after.
	 * @param Blueprint The Blueprint asset.
	 * @param Interface The interface class, e.g. /Script/WreckingBall.WB_ImpactSourceInterface.
	 * @param bKeepFunctions True: the implemented graphs stay as ordinary functions; false: they are deleted.
	 * @return Success, Neutral when the Blueprint does not list it, or Error.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Blueprint Interfaces")
	static FWB_ToolResult RemoveInterface(UBlueprint* Blueprint, UClass* Interface, bool bKeepFunctions);

	/**
	 * Changes the type of a function parameter to a struct in place, as the Details panel does, keeping its links: input of the entry node
	 * or output of the return nodes. Works on functions, event dispatchers (their signature graph) and Blueprint interface functions.
	 * Then call RefreshAllNodes on this Blueprint and on every Blueprint that calls or overrides the function. Save after.
	 * @param Blueprint The Blueprint asset that declares the function.
	 * @param FunctionName The function (graph) name, e.g. SetDestructibleState or OnDamaged.
	 * @param ParamName The parameter name, e.g. ImpactData.
	 * @param NewStruct The new struct, e.g. /Script/WreckingBall.WB_ImpactData.
	 * @return Success with the number of nodes changed, or Error (graph or parameter not found).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Blueprint Signatures")
	static FWB_ToolResult SetFunctionParamType(UBlueprint* Blueprint, FName FunctionName, FName ParamName, UScriptStruct* NewStruct);

	/**
	 * Rebuilds every node of a Blueprint from the current definitions (Refresh All Nodes: call nodes, overrides, dispatcher calls), then compiles it.
	 * Use it after SetFunctionParamType. Links whose pin names still exist are kept. Save after.
	 * @param Blueprint The Blueprint asset.
	 * @return Success, or Warning when the compile has errors.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Blueprint Signatures")
	static FWB_ToolResult RefreshAllNodes(UBlueprint* Blueprint);

	/**
	 * Replaces a Blueprint enum with another enum (e.g. a C++ UENUM) everywhere in a Blueprint: variables, parameters, pins, Switch and
	 * Select nodes. Values are matched by display name, never by index; links and default values are kept. Then refreshes and compiles.
	 * Run it on every Blueprint that references the old enum, declaring Blueprints first. Save after.
	 * @param Blueprint The Blueprint asset to update.
	 * @param OldEnum The enum to replace, e.g. a Blueprint enum /Game/Folder/E_MyEnum.E_MyEnum.
	 * @param NewEnum The new enum, e.g. /Script/WreckingBall.EWB_WallSide.
	 * @return Success with the counts, Warning when the compile has errors, or Error (a value has no match: nothing changed).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Blueprint Signatures")
	static FWB_ToolResult ReplaceEnum(UBlueprint* Blueprint, UEnum* OldEnum, UEnum* NewEnum);

	/** Lists the values of the CommonUI text styles, button styles and kit material instances that differ from the UI palette (DA_UIPalette). Changes nothing. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|UI Palette")
	static FWB_UIKitReport PreviewUIPalette();

	/**
	 * Writes the UI palette (Project Settings > Game > Wrecking Ball UI) into the text styles (TS_*), the button styles (BS_Toy_*) and the
	 * material instances of the kit surfaces, then saves the changed assets. Run it after any change of DA_UIPalette.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|UI Palette")
	static FWB_UIKitReport ApplyUIPalette();

	/**
	 * Creates a composite Font (Runtime cache) from Font Faces, e.g. Font_UI_Body with Regular, SemiBold, ExtraBold (Python cannot fill
	 * the typefaces of a font). Never overwrites an existing asset; saves the new one.
	 * @param AssetPath Full asset path, e.g. /Game/Art/UI/Fonts/Font_UI_Body.
	 * @param Typefaces One entry per typeface: Name (Regular...) and Face (a Font Face asset).
	 * @return Success with the typefaces, or Error with the reason.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|UI Palette")
	static FWB_ToolResult CreateCompositeFont(const FString& AssetPath, const TArray<FWB_UIFontTypeface>& Typefaces);

	/** Lists the ball icons and map shots of WB Tools > Content > UI Captures and whether their textures exist (Create / Update). Changes nothing. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|UI Captures")
	static FWB_CaptureReport PreviewUICaptures();

	/**
	 * Captures the icon of every ball type (DA_Ball_*) in the ball studio (DA_CaptureStudio_Ball), saves T_Icon_Ball_* in the Generated folder
	 * and writes each one in the Icon of its ball type. Run it after a ball is added or its mesh, material or the studio changes.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|UI Captures")
	static FWB_CaptureReport CaptureBallIcons();

	/** Shoots the map open in the editor from its camera tagged MapShot and saves T_MapShot_<Map>. Refused during Play In Editor. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|UI Captures")
	static FWB_CaptureReport CaptureOpenMapShot();

	/** Opens every official map in turn, shoots it from its MapShot camera, then opens the first map again. Save the open map first. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|UI Captures")
	static FWB_CaptureReport CaptureAllMapShots();

	/**
	 * Reads a crate and its shared profile (WB Tools > Content > Crate Profile): Blueprint, component, profile, corners, wall margin, maximum
	 * fill height, revision, diagnostic (Error with the correction to make) and the saved Blueprints that share the profile. Changes nothing.
	 * @param Target A crate Blueprint, a placed crate, or a crate profile asset (UWB_CrateProfile).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState GetCrateProfileState(UObject* Target);

	/** Same as GetCrateProfileState, and reports the diagnostic in the log and the toast. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState ValidateCrateProfile(UObject* Target);

	/**
	 * Creates a crate profile in the crate profile folder (Project Settings > Editor > WB Tools > Crate Profile) and assigns it to the crate
	 * Blueprint. Never overwrites an asset. Save the profile and the Blueprint after.
	 * @param Target Crate Blueprint with a Crate Profile component, or a placed crate (its real meshes give the start bounds).
	 * @param ProfileName Asset name; empty gives DA_CrateProfile_<Blueprint name without BP_PO_>.
	 * @param CopyFrom Profile to copy; None starts from the mesh bounds (then move the corners onto the inner faces).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState CreateCrateProfile(UObject* Target, const FString& ProfileName, UWB_CrateProfile* CopyFrom);

	/** Assigns a crate profile to the Crate Profile component of a crate Blueprint (None clears it; undoable). Save the Blueprint after. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState AssignCrateProfile(UBlueprint* Crate, UWB_CrateProfile* Profile);

	/**
	 * Moves one corner of a crate profile (undoable): every crate of the model follows. Save the profile after.
	 * @param bRim True for a rim corner, false for a floor corner.
	 * @param Corner Corner number, 1 to 4 (counterclockwise seen from above).
	 * @param Location New location in the frame of the Crate Profile component (cm).
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState SetCrateProfileCorner(UWB_CrateProfile* Profile, bool bRim, int32 Corner, FVector Location);

	/** Sets the wall margin and the maximum fill height of a crate profile (cm, undoable). Save the profile after. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState SetCrateProfileSettings(UWB_CrateProfile* Profile, float WallMargin, float MaxFillHeight);

	/**
	 * Generates a crate fill and shows it as a preview on the crate (devis remplissage-caisses, lot 2): static bed instances, outline of the bed
	 * collision, free objects dropped on the bed. Writes nothing to disk; the same profile, recipe and seed give the same fill. Returns the counts
	 * (bed instances, free objects asked, aimed, placed, refused), the refusal causes, the bed collision corners and every placement.
	 * @param Target A crate Blueprint (its editor opens, the preview goes in its viewport) or a placed crate.
	 * @param Recipe Crate fill recipe (UWB_CrateFillRecipe).
	 * @param Settings Crate fill settings (UWB_CrateFillSettings): the cap of free objects.
	 * @param Seed Seed of the draw; -1 uses the seed of the recipe.
	 * @param bShowBedCollision Draws the outline of the bed collision.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillReport GenerateCrateFillPreview(UObject* Target, UWB_CrateFillRecipe* Recipe, UWB_CrateFillSettings* Settings, int32 Seed,
		bool bShowBedCollision);

	/** Removes the crate fill preview of a crate Blueprint viewport or of a placed crate. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_ToolResult ClearCrateFillPreview(UObject* Target);

	/** Last crate fill report of a crate while its preview is shown (Neutral when none). Changes nothing. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillReport GetCrateFillPreview(UObject* Target);

	/** Writes a seed into a crate fill recipe (undoable), to keep the arrangement found. Save the recipe after. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_ToolResult SetCrateFillRecipeSeed(UWB_CrateFillRecipe* Recipe, int32 Seed);

	/**
	 * Saves the crate fill preview shown on a crate as a new composition (devis remplissage-caisses, lot 3): DA_CrateFillComposition_<Name> in the
	 * composition folder, written to disk. Refused when the name is taken. Returns the compositions of the crate and the saved asset.
	 * @param Target The crate Blueprint or placed crate that shows the preview (GenerateCrateFillPreview first).
	 * @param Name Name of the variant; the prefix DA_CrateFillComposition_ is added when missing.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState SaveCrateFillComposition(UObject* Target, const FString& Name);

	/** Replaces a saved composition (UWB_CrateFillComposition) by the preview shown on the crate (undoable, written to disk); every crate that shows it follows. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState OverwriteCrateFillComposition(UObject* Target, UWB_CrateFillComposition* Composition);

	/**
	 * Assigns a composition (undoable): default of a crate Blueprint, override of a placed crate, override of one crate of a group Blueprint
	 * (assembly), or level override of one crate of a placed group. Adds the Crate Fill (Group) component when missing. An incompatible
	 * composition (other profile, profile changed, product changed) is refused and the current one stays. Save the Blueprint or the level after.
	 * @param Target Crate Blueprint, placed crate, group Blueprint (BP_GRP_*) or placed group.
	 * @param Crate Child Actor component of the crate in the group (Crate_01...); None for a crate.
	 * @param Composition Composition to show; None shows no fill.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState AssignCrateFillComposition(UObject* Target, FName Crate, UWB_CrateFillComposition* Composition);

	/** Removes the override of a crate at the level of the target (placed crate, group Blueprint or placed group): it shows the inherited composition again (undoable). */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState ClearCrateFillOverride(UObject* Target, FName Crate);

	/** Compositions of a crate or of every crate of a group: composition, source (Crate Blueprint, Placed crate, Group Blueprint, Level), override flag and diagnostic. Changes nothing. */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState GetCrateFillAssignments(UObject* Target);

	/**
	 * Report of a crate or of every crate of a group (devis remplissage-caisses, lot 4): per crate the outcome (Full, Partial, Failed, No fill),
	 * bed instances, free objects asked, aimed, placed and refused, refusal causes, compatibility diagnostic, crate fill settings, tilt in this
	 * pose and points to check. Changes nothing.
	 * @param Target Crate Blueprint, placed crate, group Blueprint (BP_GRP_*) or placed group.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState ValidateCrateFill(UObject* Target);

	/**
	 * Fills one crate in one call (lot 4), with the logic of the panel: generate, save (or overwrite) the composition, remove the preview, assign
	 * it to the crate. The same inputs give the same fill; running it again makes no duplicate and changes only that crate. Returns the report of
	 * the target (as ValidateCrateFill) and the composition.
	 * @param Target Crate Blueprint, placed crate, group Blueprint (BP_GRP_*) or placed group.
	 * @param Crate Child Actor component of the crate in a group (Crate_01...); None for a crate.
	 * @param Recipe Crate fill recipe (UWB_CrateFillRecipe).
	 * @param Settings Crate fill settings (UWB_CrateFillSettings): the cap of free objects.
	 * @param Seed Seed of the draw; -1 uses the seed of the recipe.
	 * @param Name Name of the composition; the prefix DA_CrateFillComposition_ is added when missing.
	 * @param bOverwrite True replaces an existing composition of that name (every crate that shows it follows); false refuses it.
	 */
	UFUNCTION(meta = (AICallable), Category = "WB Tools|Crate Fill")
	static FWB_CrateFillAssignmentState FillCrate(UObject* Target, FName Crate, UWB_CrateFillRecipe* Recipe, UWB_CrateFillSettings* Settings,
		int32 Seed, const FString& Name, bool bOverwrite);
};

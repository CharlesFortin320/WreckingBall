// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/Framework/WB_ToolResult.h"

#include "WB_CrateProfileLibrary.generated.h"

class UBlueprint;
class UWB_CrateProfile;
class UWB_CrateProfileComponent;

/** State of a crate and its profile (WB Tools > Content > Crate Profile). Reads give a silent result; actions report it. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_CrateProfileState
{
	GENERATED_BODY()

	/** Common result: Success for a valid profile, Error with the correction to make, Warning when no profile is assigned. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	FWB_ToolResult Result;

	/** Crate Blueprint read (empty when the target is a profile asset). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	FSoftObjectPath Blueprint;

	/** Name of the crate profile component in the Blueprint (empty when it has none). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	FString ComponentName;

	/** Profile asset read (empty when none is assigned). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	FSoftObjectPath Profile;

	/** Floor corners, in the frame of the crate profile component (cm). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	TArray<FVector> FloorCorners;

	/** Rim corners, in the same order (cm). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	TArray<FVector> RimCorners;

	/** Clearance from the walls (cm). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	float WallMargin = 0.f;

	/** Maximum fill height above the floor (cm). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	float MaxFillHeight = 0.f;

	/** Fingerprint of the profile (UWB_CrateProfile::GetProfileRevision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	int32 Revision = 0;

	/** Correction to make, empty for a valid profile. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	FString Diagnostic;

	/** Blueprints whose crate profile component uses this profile (asset registry, saved assets). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Crate Profile")
	TArray<FSoftObjectPath> SharedBy;
};

/**
 * WB Tools > Content > Crate Profile (devis remplissage-caisses, lot 1): the inner volume of a crate model, shared by its Blueprints.
 * The panel, the MCP tools (WB_ContentToolset) and the viewport handles use this logic.
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_CrateProfileLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Reads a crate and its profile. Changes nothing, reports nothing.
	 * @param Target A crate Blueprint, a placed crate, or a crate profile asset.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState GetCrateProfileState(UObject* Target);

	/** Same as GetCrateProfileState, then reports the diagnostic (log and toast). */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState ValidateCrateProfile(UObject* Target);

	/**
	 * Creates a profile asset in the crate profile folder and assigns it to the crate Blueprint. Never overwrites an asset.
	 * @param Target Crate Blueprint with a crate profile component, or a placed crate of that Blueprint (its real meshes give the start bounds).
	 * @param ProfileName Asset name; empty gives the prefix of the settings + the Blueprint name without BP_PO_.
	 * @param CopyFrom Profile to copy; empty starts from the bounds of the crate meshes (move the handles onto the inner faces after).
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState CreateCrateProfile(UObject* Target, const FString& ProfileName, UWB_CrateProfile* CopyFrom);

	/** Assigns a profile to the crate profile component of a crate Blueprint (None clears it) and compiles the Blueprint. Save it after. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState AssignCrateProfile(UBlueprint* Crate, UWB_CrateProfile* Profile);

	/**
	 * Moves one corner of a profile (undoable). Every crate of the model sees it. Save the profile after.
	 * @param bRim True for a rim corner, false for a floor corner.
	 * @param Corner Corner number, 1 to 4.
	 * @param Location New location in the frame of the crate profile component (cm).
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState SetCrateProfileCorner(UWB_CrateProfile* Profile, bool bRim, int32 Corner, FVector Location);

	/** Sets the wall margin and the maximum fill height of a profile (undoable, cm). Save the profile after. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Profile")
	static FWB_CrateProfileState SetCrateProfileSettings(UWB_CrateProfile* Profile, float WallMargin, float MaxFillHeight);

	/** The crate the editor points at: the actor selected in the level, else the asset selected in the Content Browser (null when none fits). */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|Crate Profile")
	static UObject* GetSelectedCrateTarget();

	/** Correction to make on a profile, empty when it is usable (tolerances of Project Settings > Editor > WB Tools > Crate Profile). */
	static FString GetProfileDiagnostic(const UWB_CrateProfile* Profile);

	/** Crate profile component of a Blueprint (its own or inherited), null when none. */
	static UWB_CrateProfileComponent* FindProfileComponent(UBlueprint* Crate, bool* bOutInherited = nullptr);
};

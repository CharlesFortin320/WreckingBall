// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/CrateFill/WB_CrateFillLibrary.h"
#include "Tools/CrateProfile/WB_CrateProfileLibrary.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"

class SVerticalBox;
class UWB_CrateFillRecipe;
class UWB_CrateFillSettings;
struct FPropertyChangedEvent;

/**
 * WB Tools > Content > Crate Profile (devis remplissage-caisses, lot 1): the crate chosen (a crate Blueprint, a placed crate or a profile),
 * its shared profile, the corners and the diagnostic. Create or assign the profile of the model here; move the corners with the handles of
 * the Crate Profile component in the crate Blueprint viewport. The panel follows every change of the profile (handles, undo).
 * Generator section (lot 2): a recipe, crate fill settings and a seed give a fill previewed on the crate (Blueprint viewport or placed crate).
 */
class SWB_CrateProfilePanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_CrateProfilePanel) {}
	SLATE_END_ARGS()

	virtual ~SWB_CrateProfilePanel() override;

	void Construct(const FArguments& InArgs);

	/** Reads the crate and its profile again. */
	virtual void Refresh() override;

private:
	void OnObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
	void RebuildDetails();
	void RebuildFillDetails();
	TSharedRef<SWidget> MakeGenerator();
	/** Generates the fill preview with the current recipe, settings and seed. */
	void Generate();
	UBlueprint* GetCrate() const;
	UWB_CrateProfile* GetProfile() const;

	/** The crate or profile the panel shows (Use Selection). */
	TWeakObjectPtr<UObject> Target;
	FWB_CrateProfileState State;
	TSharedPtr<SVerticalBox> Details;
	FDelegateHandle PropertyChangedHandle;

	/** Generator: recipe, crate fill settings, seed and last report of the crate. */
	TWeakObjectPtr<UWB_CrateFillRecipe> Recipe;
	TWeakObjectPtr<UWB_CrateFillSettings> FillSettings;
	int32 Seed = 1;
	bool bShowBedCollision = true;
	FWB_CrateFillReport FillReport;
	TSharedPtr<SVerticalBox> FillDetails;
};

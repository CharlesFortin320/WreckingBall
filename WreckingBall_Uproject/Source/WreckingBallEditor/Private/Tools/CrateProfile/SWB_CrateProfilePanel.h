// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/CrateProfile/WB_CrateProfileLibrary.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"

class SVerticalBox;
struct FPropertyChangedEvent;

/**
 * WB Tools > Content > Crate Profile (devis remplissage-caisses, lot 1): the crate chosen (a crate Blueprint, a placed crate or a profile),
 * its shared profile, the corners and the diagnostic. Create or assign the profile of the model here; move the corners with the handles of
 * the Crate Profile component in the crate Blueprint viewport. The panel follows every change of the profile (handles, undo).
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
	UBlueprint* GetCrate() const;
	UWB_CrateProfile* GetProfile() const;

	/** The crate or profile the panel shows (Use Selection). */
	TWeakObjectPtr<UObject> Target;
	FWB_CrateProfileState State;
	TSharedPtr<SVerticalBox> Details;
	FDelegateHandle PropertyChangedHandle;
};

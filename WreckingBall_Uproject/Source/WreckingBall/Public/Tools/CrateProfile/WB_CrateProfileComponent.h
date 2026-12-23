#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "WB_CrateProfileComponent.generated.h"

class UWB_CrateProfile;

/**
 * Editor-only marker of a crate Blueprint (devis remplissage-caisses, lot 1): its transform is the frame of the crate profile, and it
 * references the profile shared by the crates of the same model. Stripped from cooked builds. Set it in the crate Blueprint only:
 * placed crates follow their Blueprint. Its handles (floor in green, rim in yellow) edit the shared profile asset.
 */
UCLASS(ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent, DisplayName = "Crate Profile"))
class WRECKINGBALL_API UWB_CrateProfileComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UWB_CrateProfileComponent();

#if WITH_EDITORONLY_DATA
	/** Inner volume of this crate model, shared by every crate Blueprint of the same geometry. Set in the crate Blueprint, not on placed crates. */
	UPROPERTY(EditDefaultsOnly, Category = "Crate Profile")
	TObjectPtr<UWB_CrateProfile> Profile;
#endif
};

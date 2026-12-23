#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "WB_CrateFillComponent.generated.h"

class UStaticMeshComponent;
class UWB_CrateFillComposition;

/**
 * Fill of a crate (devis remplissage-caisses, lot 3): shows the saved composition assigned to the crate. Its transform is the frame of the
 * crate profile: WB Tools keeps it on the transform of the Crate Profile component (which is left out of the game). The composition comes from,
 * most specific first: the level override of the group placed in the level, the override of the group Blueprint (Crate Fill Group component),
 * then the value of this component (placed crate, then crate Blueprint). The bed is built as static instances, without collision for now;
 * the free layer is shown in the editor only (the physics objects and the bed collision come with lot 4).
 */
UCLASS(ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent, DisplayName = "Crate Fill"))
class WRECKINGBALL_API UWB_CrateFillComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UWB_CrateFillComponent();

	/** Composition of this crate. Set it in the crate Blueprint for its default, or on a placed crate to override it. In a group, the group overrides win. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	TObjectPtr<UWB_CrateFillComposition> Composition;

	/** Composition shown: the override of the group (level first, then group Blueprint) when there is one, else Composition. */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	UWB_CrateFillComposition* GetEffectiveComposition() const;

	/** Name of the Child Actor component that holds this crate in its group (Crate_01...); None for a crate placed on its own. */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	FName GetGroupCrateName() const;

	/** Builds the fill of the effective composition again, in place of the previous one. */
	UFUNCTION(BlueprintCallable, Category = "Crate Fill")
	void RebuildFill();

#if WITH_EDITOR
	/** Hides the fill while the generator shows its preview on this crate, and shows it again after. */
	void SetHiddenForPreview(bool bHidden);

	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	void ClearFill();

	/** Components built for the fill: never saved, rebuilt at each registration. */
	UPROPERTY(Transient, DuplicateTransient)
	TArray<TObjectPtr<UStaticMeshComponent>> FillComponents;

#if WITH_EDITORONLY_DATA
	/** The generator shows its preview on this crate: the fill stays hidden. */
	bool bHiddenForPreview = false;
#endif
};

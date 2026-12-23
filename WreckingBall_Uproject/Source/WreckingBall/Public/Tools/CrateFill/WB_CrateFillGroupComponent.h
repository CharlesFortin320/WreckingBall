#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Tools/CrateFill/WB_CrateFillTypes.h"
#include "WB_CrateFillGroupComponent.generated.h"

class UWB_CrateFillComposition;

/**
 * Compositions of the crates of a group (devis remplissage-caisses, lot 3), such as the 2 x 2 display of the SuperMarket. Each crate is a Child
 * Actor component of the group; an override gives one crate another composition than its crate Blueprint. The overrides of the group Blueprint
 * apply to every placed group; the level overrides of a placed group win over them. Remove an override to get the inherited composition back.
 * WB Tools > Content > Crate Profile (Composition section) edits both lists.
 */
UCLASS(ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent, DisplayName = "Crate Fill Group"))
class WRECKINGBALL_API UWB_CrateFillGroupComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_CrateFillGroupComponent();

	/** Overrides of the group Blueprint, by crate (Child Actor component name). Set in the group Blueprint, at the assembly. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crate Fill")
	TArray<FWB_CrateFillOverride> AssemblyOverrides;

	/** Overrides of this placed group only, by crate. They win over the overrides of the group Blueprint. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Crate Fill")
	TArray<FWB_CrateFillOverride> LevelOverrides;

	/**
	 * Override of a crate of the group: the level override first, then the override of the group Blueprint.
	 * @param Crate Name of the Child Actor component of the crate.
	 * @param bOutFound True when the crate has an override (its composition may be empty: no fill).
	 * @param bOutFromLevel True when the override comes from the level.
	 */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	UWB_CrateFillComposition* FindOverride(FName Crate, bool& bOutFound, bool& bOutFromLevel) const;

	/** Builds the fill of every crate of the group again (after an override changes). */
	UFUNCTION(BlueprintCallable, Category = "Crate Fill")
	void RefreshCrates();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

protected:
	virtual void OnRegister() override;
};

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "WB_CrateFillComponent.generated.h"

class UPrimitiveComponent;
class UStaticMeshComponent;
class UWB_CrateBedCollisionComponent;
class UWB_CrateFillComposition;
class UWB_CrateFillSettings;
struct FHitResult;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnCrateBedReleased);

/**
 * Fill of a crate (devis remplissage-caisses, lots 3 and 4): shows the saved composition assigned to the crate. Its transform is the frame of
 * the crate profile: WB Tools keeps it on the transform of the Crate Profile component (which is left out of the game). The composition comes
 * from, most specific first: the level override of the group placed in the level, the override of the group Blueprint (Crate Fill Group
 * component), then the value of this component (placed crate, then crate Blueprint).
 * The bed is built as static instances. In game, its collision (one convex shape) is welded to the body of the crate and the free layer is
 * spawned as physics objects at the saved poses, asleep from the start. Past the tip angle or above the impact threshold of the crate fill
 * settings, the bed and its collision disappear once and the free objects wake up and fall. In the editor, the free layer is shown as meshes.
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

	/** Tip angle and impact threshold of this crate in game (DA_CrateFillSettings_*). Empty: the bed never disappears, with a warning in the log. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crate Fill")
	TObjectPtr<UWB_CrateFillSettings> Settings;

	/** Called once, when the bed and its collision disappear (tip, impact or Release Bed). */
	UPROPERTY(BlueprintAssignable, Category = "Crate Fill")
	FWB_OnCrateBedReleased OnBedReleased;

	/** Composition shown: the override of the group (level first, then group Blueprint) when there is one, else Composition. */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	UWB_CrateFillComposition* GetEffectiveComposition() const;

	/** Name of the Child Actor component that holds this crate in its group (Crate_01...); None for a crate placed on its own. */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	FName GetGroupCrateName() const;

	/** Builds the fill of the effective composition again, in place of the previous one. In game, the free objects spawned before are destroyed first. */
	UFUNCTION(BlueprintCallable, Category = "Crate Fill")
	void RebuildFill();

	/** Removes the bed and its collision now, and wakes the free objects (in game, once). */
	UFUNCTION(BlueprintCallable, Category = "Crate Fill")
	void ReleaseBed();

	/** True once the bed has disappeared. */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	bool IsBedReleased() const { return bBedReleased; }

	/** Free physics objects spawned in game by this crate and still alive. */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	TArray<AActor*> GetFreeObjects() const;

	/** Tilt of the crate from its pose at the start of the game, in degrees. */
	UFUNCTION(BlueprintPure, Category = "Crate Fill")
	float GetTiltAngle() const;

#if WITH_EDITOR
	/** Hides the fill while the generator shows its preview on this crate, and shows it again after. */
	void SetHiddenForPreview(bool bHidden);

	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ClearFill();
	void DestroyFreeObjects();

	/** In game: bed collision, free objects asleep, tip and impact watch. */
	void BuildPhysics(const UWB_CrateFillComposition* Fill);

	/** Primitive that carries the crate: the first primitive above this component (the physics body of the crate). */
	UPrimitiveComponent* FindCrateBody() const;

	void CheckTilt();

	/** Shrinks the instances of the released bed, then clears the fill at the end of Bed Shrink Duration. */
	void UpdateBedShrink();

	UFUNCTION()
	void HandleCrateHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse,
		const FHitResult& Hit);

	/** Components built for the fill: never saved, rebuilt at each registration. */
	UPROPERTY(Transient, DuplicateTransient)
	TArray<TObjectPtr<UStaticMeshComponent>> FillComponents;

	/** Collision of the bed, in game only. */
	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<UWB_CrateBedCollisionComponent> BedCollision;

	/** Body of the crate watched for hits. */
	TWeakObjectPtr<UPrimitiveComponent> CrateBody;

	/** Free objects spawned in game. They stay in the level when the crate goes. */
	TArray<TWeakObjectPtr<AActor>> FreeObjects;

	/** Up axis of the crate at the start of the game (world). */
	FVector StartUp = FVector::UpVector;

	FTimerHandle TiltTimer;

	FTimerHandle ShrinkTimer;

	/** Instance transforms of each fill component when the bed shrink started (same order as FillComponents). */
	TArray<TArray<FTransform>> ShrinkStartTransforms;

	/** Game time at which the bed shrink started. */
	double ShrinkStartTime = 0.0;

	bool bBedReleased = false;

	/** Hits count only once the crate has come to rest a first time: the settling of the start (on physics shelves, against the other crates) is not a hit. */
	bool bImpactArmed = false;

#if WITH_EDITORONLY_DATA
	/** The generator shows its preview on this crate: the fill stays hidden. */
	bool bHiddenForPreview = false;
#endif
};

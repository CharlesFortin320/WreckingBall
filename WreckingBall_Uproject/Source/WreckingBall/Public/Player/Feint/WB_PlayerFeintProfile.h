#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Curves/CurveFloat.h"
#include "GameplayTagContainer.h"
#include "WB_PlayerFeintProfile.generated.h"

class UAnimSequenceBase;
class USoundBase;

/**
 * Tuning of the feint of the ball carrier (UWB_PlayerFeintComponent, DA_PlayerFeint_Default, devis feinte).
 * The feint replaces the Dash while holding the ball: a scripted move along the stick with a full turn, immune to Dashes and small thrown objects
 * during the turn. The energy cost is in UWB_PlayerEnergyProfile (FeintEnergyCost), with the other action costs.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Player"))
class WRECKINGBALL_API UWB_PlayerFeintProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UWB_PlayerFeintProfile();

	// ---- Movement ----

	/** Distance in cm travelled by a feint (flat, along the stick). With FeintDuration, sets the feint speed (half the Dash speed to start). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement", meta = (ClampMin = "0", Units = "Centimeters"))
	float FeintDistance = 350.f;

	/** Seconds a feint lasts: the move and the full turn. The feint montage is played at the rate that makes it last this long. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement", meta = (ClampMin = "0.05", Units = "Seconds"))
	float FeintDuration = 0.4f;

	/**
	 * Optional: share of FeintDistance travelled (0..1, Y) at each share of FeintDuration (0..1, X). Its slope is the speed profile.
	 * No key: constant speed (linear).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement")
	FRuntimeFloatCurve FeintSpeedCurve;

	/**
	 * True: the ball is the pivot of the 360 (user request 2026-11-29). The player steps over the ball (FeintPivotEnterShare), then turns on the spot
	 * right above it while both go straight along the feint direction; the ball passes through the player meanwhile. False: the player goes straight
	 * and the ball follows in front of the feet.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement")
	bool bFeintPivotOnBall = true;

	/** Share of FeintDuration (0..1) the player takes to step over the ball at the start of the feint (bFeintPivotOnBall). 0: at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "bFeintPivotOnBall"))
	float FeintPivotEnterShare = 0.4f;

	/**
	 * Share of FeintDuration (0..1), at the end of the feint, the player takes to step off the ball (bFeintPivotOnBall): the ball comes out in front of the feet,
	 * at the distance it had at the start, along the feint direction. 0: the player ends on the ball and the dribble brings it out after the feint.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "bFeintPivotOnBall"))
	float FeintPivotExitShare = 0.4f;

	/** Seconds of the linear blend from the feint speed to the normal move speed (walk or sprint, along the stick) after the feint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement", meta = (ClampMin = "0", Units = "Seconds"))
	float FeintExitBlendDuration = 0.25f;

	/** Seconds after the end of a feint before a new feint is accepted. A Dash press during a feint is ignored (not remembered). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Movement", meta = (ClampMin = "0", Units = "Seconds"))
	float FeintCooldown = 0.05f;

	// ---- Rotation ----

	/**
	 * Share of the turn done (0..1, Y) at each share of FeintDuration (0..1, X). The turn is one full 360 degrees, plus the short correction
	 * from the start facing to the feint direction, so the player ends facing the feint direction. Default: ease in-out. No key: linear turn.
	 * Also drives the immunity window (FeintImmunityStart / FeintImmunityEnd).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Rotation")
	FRuntimeFloatCurve FeintRotationCurve;

	/** Half angle in degrees of the cone in front of the player where an enemy sets the axis of the turn direction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Rotation", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float FeintEnemyConeAngle = 60.f;

	/** Range in cm of that cone (same as CarrierPressureFrontDistance of the bots). The closest enemy inside sets the axis; none: the player facing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Rotation", meta = (ClampMin = "0", Units = "Centimeters"))
	float FeintEnemyConeDistance = 400.f;

	/** Angle in degrees between the feint direction and the axis under which the feint is "straight on the axis": clockwise turn. Right of the axis: clockwise; left: counterclockwise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Rotation", meta = (ClampMin = "0", ClampMax = "90", Units = "Degrees"))
	float FeintStraightAngleThreshold = 10.f;

	// ---- Immunity ----

	/** Share of the turn (0..1, progress of FeintRotationCurve) where the immunity opens. 0: from the start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Immunity", meta = (ClampMin = "0", ClampMax = "1"))
	float FeintImmunityStart = 0.f;

	/** Share of the turn (0..1) where the immunity closes. 1: until the end of the turn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Immunity", meta = (ClampMin = "0", ClampMax = "1"))
	float FeintImmunityEnd = 1.f;

	/** Biggest thrown object (Object.Size.*) with no effect during the immunity window. An object with no size counts as Small. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Immunity", meta = (Categories = "Object.Size"))
	FGameplayTag FeintImmuneMaxObjectSize;

	/** Smallest thrown object (Object.Size.*) that knocks the feinting player Down (ball dropped), at any time of the feint. Needs the stun speed (StunMinImpactSpeed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Immunity", meta = (Categories = "Object.Size"))
	FGameplayTag FeintKnockdownMinObjectSize;

	/** Smallest angle in degrees between the deflected dasher and the contact normal: even a head-on Dash on a feinting player is sent to the side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Immunity", meta = (ClampMin = "0", ClampMax = "89", Units = "Degrees"))
	float FeintDeflectMinAngle = 25.f;

	/** Share of its Dash speed kept by the deflected dasher (0..1): the bounce slides Dash speed x this x RecoilDuration of the hit profile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Immunity", meta = (ClampMin = "0", ClampMax = "1"))
	float FeintDeflectSpeedFactor = 0.6f;

	// ---- Obstacles ----

	/** Simulated physics objects (Object.Size.*) at least this big stop the feint like a wall (bounce, Recoiling). Smaller ones are walked through. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Obstacles", meta = (Categories = "Object.Size"))
	FGameplayTag FeintBlockingMinObjectSize;

	/** A standing player on the path is walked around. Under this angle in degrees between the feint and the contact normal (nearly head-on), the player steps aside on the turn side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Obstacles", meta = (ClampMin = "0", ClampMax = "90", Units = "Degrees"))
	float FeintAvoidHeadOnAngle = 20.f;

	/** Damage used only to size the wobble of a destructible hit by the feint (between DamageLight and DamageStrong of its wobble). The feint never deals damage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Obstacles", meta = (ClampMin = "0"))
	float FeintWobbleDamage = 10.f;

	// ---- Buffered actions ----

	/** Seconds after the end of the feint (back to Free) before a kick or a pass pressed during the feint is executed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Buffer", meta = (ClampMin = "0", Units = "Seconds"))
	float FeintActionBufferDelay = 0.15f;

	// ---- Animation and sounds ----

	/**
	 * Key pose held during the feint (cosmetic only: the code moves and turns the player), e.g. AS_Feint_Pose. Played in FeintAnimSlot as a dynamic montage:
	 * it blends in over FeintPivotEnterShare and out over FeintPivotExitShare of the feint. Empty: no animation.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Feedback")
	TObjectPtr<UAnimSequenceBase> FeintPoseAnim;

	/** Slot of the Animation Blueprint where FeintPoseAnim plays (a Slot node of that name must be in the AnimGraph). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Feedback")
	FName FeintAnimSlot = TEXT("DefaultSlot");

	/** Sound at the start of the feint. Empty: no sound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Feedback")
	TObjectPtr<USoundBase> FeintStartSound;

	/** Sound of the foot on the ball during the turn, played at FeintBallTouchFraction of the feint. Empty: no sound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Feedback")
	TObjectPtr<USoundBase> FeintBallTouchSound;

	/** Share of FeintDuration (0..1) where FeintBallTouchSound plays. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Feedback", meta = (ClampMin = "0", ClampMax = "1"))
	float FeintBallTouchFraction = 0.3f;

	/** Sound when a Dash bounces off the feinting player. Empty: no sound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feint|Feedback")
	TObjectPtr<USoundBase> FeintDeflectSound;

	/** Feint speed in cm/s (FeintDistance / FeintDuration). Read-only, refreshed on each edit. */
	UPROPERTY(VisibleAnywhere, Transient, Category = "Feint|Preview", meta = (Units = "CentimetersPerSecond"))
	float PreviewFeintSpeed = 0.f;

	/** Share (0..1) of the turn done at Alpha (0..1 of FeintDuration): FeintRotationCurve, linear when empty. */
	float EvaluateRotation(float Alpha) const;

	/** Share (0..1) of FeintDistance travelled at Alpha (0..1 of FeintDuration): FeintSpeedCurve, linear when empty. */
	float EvaluateDistance(float Alpha) const;

	virtual void PostLoad() override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	void RefreshPreview();
};

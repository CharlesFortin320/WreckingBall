#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WB_PhysicsProfile.generated.h"

class UPhysicalMaterial;
class UWB_BallDribbleProfile;

/**
 * Physics profile of a ball or a physics object (devis nettoyage-doublons, lot D1): mass, damping, kick, impact damage, attached objects,
 * trail, grab and dribble. Parent of the Blueprint PDA_PhysicsProfile, whose Data Assets (DA_Physics_*, DA_BallPhysics_*) keep their values:
 * the property names are the ones of the old Blueprint variables, so the values load by name.
 * Defaults equal the old Blueprint defaults: a Data Asset only stores the values that differ from them.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Physics"))
class WRECKINGBALL_API UWB_PhysicsProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ---- Physics ----

	/** Ball mass in kg (mass override). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	double MassKg = 0.0;

	/** Air drag on movement. Higher slows the ball faster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	double LinearDamping = 0.0;

	/** Drag on spin. Higher stops rotation faster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	double AngularDamping = 0.0;

	/** Maximum spin speed in degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	double MaxAngularVelocity = 0.0;

	/** Optional friction and bounce override. Empty keeps the mesh material. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	TObjectPtr<UPhysicalMaterial> PhysicalMaterial;

	// ---- Kick ----

	/** Maximum speed in cm/s this object can reach from a kick. 0 = no cap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kick")
	double MaxKickSpeed = 0.0;

	/** Maximum upward angle in degrees randomly added to a kick (0 to this value). 0 = always straight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kick")
	double KickMaxLoftAngle = 0.0;

	/** Speed in cm/s under which a kicked ball can be caught again by walking into it. Above it, only the defense stance catches it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kick")
	double KickedReleaseSpeed = 400.0;

	/** Impulse applied to this object by a full kick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kick")
	double KickImpulse = 20000.0;

	// ---- Destruction ----

	/** Multiplier applied to the damage this object deals to destructibles. Lower for soft objects. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	double DamageMultiplier = 1.0;

	/** Perpendicular impact speed in cm/s below which this object deals no damage, only light feedback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	double MinImpactSpeed = 200.0;

	/** Maximum number of destructible states a single impact from this object can advance. 1 = never skips a state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	int32 MaxStatesPerHit = 1;

	// ---- Attached ----

	/** Hit speed in cm/s above which an attached object falls off its wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attached")
	double DetachImpactSpeed = 300.0;

	/** Distance in cm from a wall impact within which attached objects on the hit side fall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attached")
	double DetachRadius = 150.0;

	/** Strength of the push applied to an attached object when it falls off its wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attached")
	double DetachImpulse = 100.0;

	/** Seconds after detaching during which the object deals no impact damage. 0 = no grace. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attached")
	double DetachGraceSeconds = 0.0;

	/** Damage a single hit on its wall must deal for this attached object to roll a shake-off (ShakeDetachChance), even far from the impact. 0 = no shake-off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attached")
	double ShakeDetachMinDamage = 0.0;

	/** Chance (0 to 1) that this attached object falls when a hit on its wall deals at least ShakeDetachMinDamage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attached")
	double ShakeDetachChance = 0.0;

	// ---- Trail ----

	/** Speed (cm/s) above which the speed trail turns on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trail")
	double TrailStartSpeed = 800.0;

	/** Speed (cm/s) under which a lit trail turns off. Keep it below TrailStartSpeed to avoid flickering. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trail")
	double TrailStopSpeed = 450.0;

	/** Sudden velocity change (cm/s in one frame) that turns the trail on: kicks, Dashes, walls, thrown objects. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trail")
	double TrailImpactSpeed = 800.0;

	// ---- Grab ----

	/** Stiffness of the spring that holds a grabbed object at the hands. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	double GrabLinearStiffness = 750.0;

	/** Damping of the spring that holds a grabbed object at the hands. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	double GrabLinearDamping = 200.0;

	/** How this object is held (Grab.Mode.*). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab", meta = (Categories = "Grab.Mode"))
	FGameplayTag GrabMode = FGameplayTag::RequestGameplayTag(TEXT("Grab.Mode.Centered"), false);

	/** Size of this object (read by the grab and by the AI to choose what to pick up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	FGameplayTag SizeTag;

	// ---- Dribble ----

	/** Dribble settings of this ball (WB_BallDribbleProfile). Empty: the DefaultProfile of the player's WB_BallDribbleComponent (DA_BallDribble_Default) is used. Ignored by objects that are not balls. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dribble")
	TObjectPtr<UWB_BallDribbleProfile> DribbleProfile;
};

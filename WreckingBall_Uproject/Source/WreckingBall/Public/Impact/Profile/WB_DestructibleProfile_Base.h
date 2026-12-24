#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Impact/Destructible/WB_WobbleTypes.h"
#include "WB_DestructibleProfile_Base.generated.h"

class UCurveFloat;
class UWB_ImpactFeedbackProfile;

/**
 * Health, armor, damage curve, feedback and wobble of a destructible (devis nettoyage-doublons, lot D1).
 * Parent of the Blueprint PDA_DestructibleProfile, whose Data Assets keep their values: the property names are the ones of the
 * old Blueprint variables, so the values load by name. Defaults equal the old Blueprint defaults; the default asset references
 * (damage curve, impact feedback) are set on the Blueprint class, not in C++.
 * Children: UWB_DestructibleWallProfile, UWB_DestructibleGlassProfile, UWB_DestructibleColumnProfile.
 */
UCLASS(BlueprintType, Abstract, meta = (WBCollection = "Collection.Design.Destruction"))
class WRECKINGBALL_API UWB_DestructibleProfile_Base : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Physical Surface of this destructible, used to pick impact sounds and FX when the impact data has none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	TEnumAsByte<EPhysicalSurface> SurfaceType = SurfaceType_Default;

	/** Starting health of the destructible. Impact damage is subtracted from it; at 0 the destructible is Destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	double MaxHealth = 100.0;

	/** Health percentage (0–100) below which the state goes from Intact to Damaged. 99 means the first real hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	double DamagedThresholdPercent = 99.0;

	/** Armor. An impact dealing less damage than this removes no health and only plays the light feedback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	double MinDamagePerHit = 10.0;

	/** Converts impact energy (0.5 × mass in kg × perpendicular speed in m/s²) into damage. Edit the curve to tune how hard objects must hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	TObjectPtr<UCurveFloat> EnergyToDamageCurve;

	/** Seconds during which the same actor cannot damage this destructible again. Shared by hits, the ball scan and the Dash. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	double HitCooldown = 0.2;

	/**
	 * When true, the destructible never breaks (devis bandes-hockey, HB-1). Damage is still computed and, when it passes the
	 * armor, plays the accepted feedback, OnDamaged, the wobble and the notice to dependents, but health never drops and the
	 * state stays Intact. Off by default: every other destructible keeps its usual behavior.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destruction")
	bool bIndestructible = false;

	/** Sounds and Niagara FX played on impacts, chosen by Physical Surface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
	TObjectPtr<UWB_ImpactFeedbackProfile> ImpactFeedback;

	/** Wobble tuning used by WB_WobbleComponent. AngleLight or DurationLight at 0 disables the wobble (glass, doors). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wobble")
	FWB_WobbleSettings Wobble;
};

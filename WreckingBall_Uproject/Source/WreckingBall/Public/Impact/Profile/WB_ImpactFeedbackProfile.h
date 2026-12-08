#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Chaos/ChaosEngineInterface.h"
#include "WB_ImpactFeedbackProfile.generated.h"

class USoundBase;
class UNiagaraSystem;
class USoundAttenuation;
class USoundConcurrency;

/**
 * Sounds and Niagara FX played on impacts, chosen by Physical Surface (devis nettoyage-doublons, lot D1).
 * Parent of the Blueprint PDA_ImpactFeedback, whose Data Assets keep their values: the property names are the ones of the
 * old Blueprint variables, so the values load by name. Defaults equal the old Blueprint defaults.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Feedback"))
class WRECKINGBALL_API UWB_ImpactFeedbackProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ---- Feedback ----

	/** Sound per Physical Surface for impacts that remove no health. Missing surfaces fall back to Default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<USoundBase>> LightSounds;

	/** Sound per Physical Surface for impacts that remove health. Missing surfaces fall back to Default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<USoundBase>> HeavySounds;

	/** Niagara FX per Physical Surface for impacts that remove no health. Missing surfaces fall back to Default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<UNiagaraSystem>> LightFX;

	/** Niagara FX per Physical Surface for impacts that remove health. Missing surfaces fall back to Default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<UNiagaraSystem>> HeavyFX;

	// ---- Variation ----

	/** Lowest random pitch multiplier applied to impact sounds (1 = unchanged). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback|Variation")
	double PitchMin = 1.0;

	/** Highest random pitch multiplier applied to impact sounds (1 = unchanged). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback|Variation")
	double PitchMax = 1.0;

	/** Lowest random volume multiplier applied to impact sounds (1 = unchanged). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback|Variation")
	double VolumeMin = 1.0;

	/** Highest random volume multiplier applied to impact sounds (1 = unchanged). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback|Variation")
	double VolumeMax = 1.0;

	// ---- Budget ----

	/** Attenuation used by every impact sound of this profile. Empty: the sound asset's own attenuation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback|Budget")
	TObjectPtr<USoundAttenuation> SoundAttenuation;

	/** Concurrency used by impact sounds (max voices, oldest stopped first). Empty: the sound asset's own concurrency. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Feedback|Budget")
	TObjectPtr<USoundConcurrency> SoundConcurrency;
};

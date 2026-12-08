#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Chaos/ChaosEngineInterface.h"
#include "WB_ImpactTypes.generated.h"

/**
 * One impact on an impact receiver (devis nettoyage-doublons, lot D3). Replaces the Blueprint struct STR_ImpactData (same field names).
 * Built by the impact sources (ball scan, Dash, physics hit) and passed to ApplyImpact of the receiver.
 */
USTRUCT(BlueprintType, meta = (DisplayName = "WB Impact Data"))
struct WRECKINGBALL_API FWB_ImpactData
{
	GENERATED_BODY()

	/** World location of the impact (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	FVector Location = FVector::ZeroVector;

	/** World normal of the hit surface, pointing toward the attacker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	FVector Normal = FVector::ZeroVector;

	/** Velocity of the source at the impact (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	FVector Velocity = FVector::ZeroVector;

	/** Actor that hits (ball, physics object, Dashing character). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	TObjectPtr<AActor> Source = nullptr;

	/** Actor responsible for the impact (the player who kicked, threw or Dashed). Empty when nobody is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	TObjectPtr<AActor> Instigator = nullptr;

	/** Kind of impact (Impact.Type.*): Contact (physics hit), PredictiveScan (kick scan of the ball), Dash (the whole speed counts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact", meta = (Categories = "Impact.Type"))
	FGameplayTag ImpactType;

	/** Physical surface hit, for the impact feedback (sound, FX). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	TEnumAsByte<EPhysicalSurface> SurfaceType = SurfaceType_Default;
};

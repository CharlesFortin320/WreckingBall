#pragma once

#include "CoreMinimal.h"
#include "Impact/Profile/WB_DestructibleProfile_Base.h"
#include "GameplayTagContainer.h"
#include "WB_DestructibleGlassProfile.generated.h"

class UNiagaraSystem;
class UMaterialInterface;

/**
 * Profile of a destructible glass pane (devis nettoyage-doublons, lot D1).
 * Parent of the Blueprint PDA_DestructibleGlassProfile; same property names as its old Blueprint variables.
 * The default shatter FX is set on the Blueprint class, not in C++.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Destruction"))
class WRECKINGBALL_API UWB_DestructibleGlassProfile : public UWB_DestructibleProfile_Base
{
	GENERATED_BODY()

public:
	/** Niagara system played once when the glass shatters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass")
	TObjectPtr<UNiagaraSystem> ShatterFX;

	/**
	 * Material applied to the glass slot when the pane enters the Damaged state, so a cracked pane reads at a glance.
	 * Empty keeps the intact material (default).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass")
	TObjectPtr<UMaterialInterface> DamagedGlassMaterial;

	/**
	 * Impact types on the supporting board (hockey board) that can wear this pane. Empty disables the board transfer (default).
	 * Hockey glass: Impact.Type.Dash.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass|Board Transfer")
	FGameplayTagContainer BoardTransferImpactTypes;

	/** Probability (0–1) that an accepted hit on the board, of a listed impact type, also damages this pane. 0 disables the transfer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass|Board Transfer", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	double BoardTransferChance = 0.0;

	/** Lowest multiplier applied to the board hit's damage when it transfers to this pane (picked at random between Min and Max). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass|Board Transfer", meta = (ClampMin = "0.0", UIMin = "0.0"))
	double BoardTransferDamageMin = 1.0;

	/** Highest multiplier applied to the board hit's damage when it transfers to this pane (picked at random between Min and Max). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass|Board Transfer", meta = (ClampMin = "0.0", UIMin = "0.0"))
	double BoardTransferDamageMax = 1.0;

	/**
	 * Health floor the board transfer never crosses: a hit on the board can wear the pane down to this value but never shatters it.
	 * The transfer ignores the pane's armor (MinDamagePerHit) and goes through the usual state change (Intact to Damaged).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass|Board Transfer", meta = (ClampMin = "0.0", UIMin = "0.0"))
	double BoardTransferMinHealth = 1.0;
};

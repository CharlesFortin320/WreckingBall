#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "WB_CosmeticCatalog.generated.h"

class UWB_BallType;
class UWB_CosmeticPiece;

/** One tab of the Cosmetic station: a slot of the look, or the starting ball. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_CosmeticSlotInfo
{
	GENERATED_BODY()

	/** Slot shown by this tab (Cosmetic.Slot.*). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic", meta = (Categories = "Cosmetic.Slot"))
	FGameplayTag SlotTag;

	/** Label of the tab (String Table ST_UI_Stations, Cosmetic.Tab.*). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FText Label;

	/** Provisional icon of the pieces of this slot that have no captured Icon yet (texture or material), tinted with their Placeholder Icon Color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic", meta = (AllowedClasses = "/Script/Engine.Texture2D,/Script/Engine.MaterialInterface"))
	TObjectPtr<UObject> PlaceholderIcon;

	/** This tab shows the balls (starting ball, HM-20) instead of pieces. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	bool bShowsBalls = false;
};

/** Range of a ball stat mapped to an empty (Min) and a full (Max) bar in the Ball tab. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_BallStatRange
{
	GENERATED_BODY()

	/** Value shown as an empty bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	float Min = 0.f;

	/** Value shown as a full bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	float Max = 1.f;
};

/**
 * Content of the Cosmetic station (devis main-menu-hub lot C, H7): its tabs, in order, and every cosmetic piece of the game.
 * One catalog for the project (DA_CosmeticCatalog), set in Project Settings > Game > Wrecking Ball Cosmetics and read by UWB_CosmeticLibrary.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Cosmetic"))
class WRECKINGBALL_API UWB_CosmeticCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Tabs of the Cosmetic station, left to right (LB / RB). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Tabs", meta = (TitleProperty = "SlotTag"))
	TArray<FWB_CosmeticSlotInfo> Slots;

	/** Every cosmetic piece of the game. A piece missing here is never shown nor applied. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Pieces")
	TArray<TObjectPtr<UWB_CosmeticPiece>> Pieces;

	/** Ball tab: balls a player can pick as starting ball, in the order of the prev / next arrows. A ball missing here is not shown in the station. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Ball Tab")
	TArray<TObjectPtr<UWB_BallType>> Balls;

	/** Ball tab: mass (kg, Mass Kg of the ball physics profile) shown as an empty and a full Weight bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Ball Tab")
	FWB_BallStatRange WeightRange;

	/** Ball tab: restitution of the ball physical material (0 = no bounce, 1 = full bounce) shown as an empty and a full Bounce bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Ball Tab")
	FWB_BallStatRange BounceRange;

	/** Ball tab: Damage Multiplier of the ball physics profile shown as an empty and a full Breakage bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Ball Tab")
	FWB_BallStatRange BreakageRange;

	/** PLACEHOLDER until the per-player "seen" save exists (H7): pieces shown with the NEW badge for every player. Empty it then. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Placeholder")
	TArray<TObjectPtr<UWB_CosmeticPiece>> PlaceholderNewPieces;
};

/** Project setting that points to the cosmetic catalog of the game. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Wrecking Ball Cosmetics"))
class WRECKINGBALL_API UWB_CosmeticDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Cosmetic catalog (DA_CosmeticCatalog) read by UWB_CosmeticLibrary. Empty: the Cosmetic station shows nothing and a warning is logged. */
	UPROPERTY(Config, EditAnywhere, Category = "Cosmetics")
	TSoftObjectPtr<UWB_CosmeticCatalog> CosmeticCatalog;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};

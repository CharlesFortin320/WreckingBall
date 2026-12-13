#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_CosmeticLibrary.generated.h"

class UWB_BallType;
class UWB_CosmeticCatalog;
class UWB_CosmeticPiece;

/** Stats of a ball shown in the Ball tab of the Cosmetic station: raw values from its physics profile and bar fills (0-1). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_BallStats
{
	GENERATED_BODY()

	/** Mass of the ball (kg), from Mass Kg of its physics profile. */
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetic|Ball")
	float MassKg = 0.f;

	/** Restitution of the ball physical material (0-1). */
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetic|Ball")
	float Restitution = 0.f;

	/** Damage Multiplier of the ball physics profile. */
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetic|Ball")
	float DamageMultiplier = 0.f;

	/** Fill of the Weight bar (0-1), from the Weight Range of the catalog. */
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetic|Ball")
	float WeightFill = 0.f;

	/** Fill of the Bounce bar (0-1), from the Bounce Range of the catalog. */
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetic|Ball")
	float BounceFill = 0.f;

	/** Fill of the Breakage bar (0-1), from the Breakage Range of the catalog. */
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetic|Ball")
	float BreakageFill = 0.f;
};

/**
 * Logic of the Cosmetic station (devis main-menu-hub lot C, H7): reads the catalog of Project Settings > Game > Wrecking Ball Cosmetics,
 * lists the pieces of a slot, and builds a new look when a piece is equipped. The look is saved by UWB_ProfileSubsystem::SetLocalPlayerLook,
 * which sends it to the server (UWB_PlayerRequestComponent): the widgets keep no state.
 */
UCLASS()
class WRECKINGBALL_API UWB_CosmeticLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Cosmetic catalog of the project. Null (and a warning in the log, once) when the project setting is empty. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic")
	static UWB_CosmeticCatalog* GetCosmeticCatalog();

	/** Pieces of the catalog in Slot, sorted by Sort Order. Empty when the catalog is missing. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic", meta = (GameplayTagFilter = "Cosmetic.Slot"))
	static TArray<UWB_CosmeticPiece*> GetSlotPieces(FGameplayTag Slot);

	/** Piece of the catalog whose Piece Tag is PieceTag. Null when no piece has it. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic", meta = (GameplayTagFilter = "Cosmetic.Piece"))
	static UWB_CosmeticPiece* FindPiece(FGameplayTag PieceTag);

	/** Piece of Look worn in Slot. Null when the look wears nothing there. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic", meta = (GameplayTagFilter = "Cosmetic.Slot"))
	static UWB_CosmeticPiece* GetEquippedPiece(const FWB_PlayerLook& Look, FGameplayTag Slot);

	/** True when Look wears Piece. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic")
	static bool IsPieceEquipped(const FWB_PlayerLook& Look, const UWB_CosmeticPiece* Piece);

	/** Copy of Look that wears Piece, in place of the piece it wore in the same slot. Look unchanged when Piece is null or has no tags. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic")
	static FWB_PlayerLook EquipPiece(const FWB_PlayerLook& Look, const UWB_CosmeticPiece* Piece);

	/** Copy of Look that wears nothing in Slot. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic", meta = (GameplayTagFilter = "Cosmetic.Slot"))
	static FWB_PlayerLook UnequipSlot(const FWB_PlayerLook& Look, FGameplayTag Slot);

	/** True when the local player at LocalIndex (0 = P1) can wear Piece. For now: Unlocked By Default (the per-player unlocks come later). */
	UFUNCTION(BlueprintPure, Category = "Cosmetic")
	static bool IsPieceUnlocked(const UWB_CosmeticPiece* Piece, int32 LocalIndex);

	/** True when Piece shows the NEW badge for the local player at LocalIndex. PLACEHOLDER: Placeholder New Pieces of the catalog, same for all. */
	UFUNCTION(BlueprintPure, Category = "Cosmetic")
	static bool IsPieceNew(const UWB_CosmeticPiece* Piece, int32 LocalIndex);

	/**
	 * Stats of Ball for the Ball tab, read from the physics profile of its Ball Class (UWB_ImpactSourceInterface on the class default object;
	 * loads the class when needed). Returns false, with a warning, when the ball has no class, no profile or the catalog is missing.
	 */
	UFUNCTION(BlueprintCallable, Category = "Cosmetic", meta = (ReturnDisplayName = "Found"))
	static bool GetBallStats(const UWB_BallType* Ball, FWB_BallStats& OutStats);
};

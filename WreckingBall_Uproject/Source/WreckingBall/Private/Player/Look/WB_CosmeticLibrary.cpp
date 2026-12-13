#include "Player/Look/WB_CosmeticLibrary.h"

#include "Ball/Type/WB_BallType.h"
#include "GameFramework/Actor.h"
#include "Impact/Interface/WB_ImpactSourceInterface.h"
#include "Impact/Profile/WB_PhysicsProfile.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Player/Look/WB_CosmeticCatalog.h"
#include "Player/Look/WB_CosmeticPiece.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_CosmeticLibrary)

DEFINE_LOG_CATEGORY_STATIC(LogWBCosmetic, Log, All);

namespace WB_CosmeticLibrary_Private
{
	/** Fill (0-1) of Value in Range; a flat range gives a full bar when Value reaches it. */
	float GetFill(float Value, const FWB_BallStatRange& Range)
	{
		const float Span = Range.Max - Range.Min;
		if (FMath::IsNearlyZero(Span))
		{
			return Value >= Range.Max ? 1.f : 0.f;
		}
		return FMath::Clamp((Value - Range.Min) / Span, 0.f, 1.f);
	}
}

UWB_CosmeticCatalog* UWB_CosmeticLibrary::GetCosmeticCatalog()
{
	const UWB_CosmeticDeveloperSettings* Settings = GetDefault<UWB_CosmeticDeveloperSettings>();
	UWB_CosmeticCatalog* Catalog = Settings ? Settings->CosmeticCatalog.LoadSynchronous() : nullptr;
	if (!Catalog)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBCosmetic, Warning, TEXT("No cosmetic catalog: set Project Settings > Game > Wrecking Ball Cosmetics > Cosmetic Catalog (DA_CosmeticCatalog)."));
		}
	}
	return Catalog;
}

TArray<UWB_CosmeticPiece*> UWB_CosmeticLibrary::GetSlotPieces(FGameplayTag Slot)
{
	TArray<UWB_CosmeticPiece*> Result;
	const UWB_CosmeticCatalog* Catalog = GetCosmeticCatalog();
	if (!Catalog || !Slot.IsValid())
	{
		return Result;
	}
	for (UWB_CosmeticPiece* Piece : Catalog->Pieces)
	{
		if (Piece && Piece->SlotTag == Slot)
		{
			Result.Add(Piece);
		}
	}
	// Stable: equal Sort Order keeps the catalog order.
	Result.StableSort([](const UWB_CosmeticPiece& A, const UWB_CosmeticPiece& B) { return A.SortOrder < B.SortOrder; });
	return Result;
}

UWB_CosmeticPiece* UWB_CosmeticLibrary::FindPiece(FGameplayTag PieceTag)
{
	const UWB_CosmeticCatalog* Catalog = PieceTag.IsValid() ? GetCosmeticCatalog() : nullptr;
	if (!Catalog)
	{
		return nullptr;
	}
	for (UWB_CosmeticPiece* Piece : Catalog->Pieces)
	{
		if (Piece && Piece->PieceTag == PieceTag)
		{
			return Piece;
		}
	}
	return nullptr;
}

UWB_CosmeticPiece* UWB_CosmeticLibrary::GetEquippedPiece(const FWB_PlayerLook& Look, FGameplayTag Slot)
{
	for (const FGameplayTag& PieceTag : Look.Pieces)
	{
		UWB_CosmeticPiece* Piece = FindPiece(PieceTag);
		if (Piece && Piece->SlotTag == Slot)
		{
			return Piece;
		}
	}
	return nullptr;
}

bool UWB_CosmeticLibrary::IsPieceEquipped(const FWB_PlayerLook& Look, const UWB_CosmeticPiece* Piece)
{
	return Piece && Piece->PieceTag.IsValid() && Look.Pieces.Contains(Piece->PieceTag);
}

FWB_PlayerLook UWB_CosmeticLibrary::EquipPiece(const FWB_PlayerLook& Look, const UWB_CosmeticPiece* Piece)
{
	if (!Piece || !Piece->PieceTag.IsValid() || !Piece->SlotTag.IsValid())
	{
		UE_LOG(LogWBCosmetic, Warning, TEXT("EquipPiece: %s has no Piece Tag or Slot Tag, look unchanged."), *GetNameSafe(Piece));
		return Look;
	}
	FWB_PlayerLook Result = UnequipSlot(Look, Piece->SlotTag);
	Result.Pieces.Add(Piece->PieceTag);
	return Result;
}

FWB_PlayerLook UWB_CosmeticLibrary::UnequipSlot(const FWB_PlayerLook& Look, FGameplayTag Slot)
{
	FWB_PlayerLook Result = Look;
	Result.Pieces.RemoveAll([Slot](const FGameplayTag& PieceTag)
	{
		const UWB_CosmeticPiece* Piece = FindPiece(PieceTag);
		return Piece && Piece->SlotTag == Slot;
	});
	return Result;
}

bool UWB_CosmeticLibrary::IsPieceUnlocked(const UWB_CosmeticPiece* Piece, int32 LocalIndex)
{
	// LocalIndex is kept for the per-player unlocks (pieces found in the maps, later chantier).
	return Piece && Piece->bUnlockedByDefault;
}

bool UWB_CosmeticLibrary::IsPieceNew(const UWB_CosmeticPiece* Piece, int32 LocalIndex)
{
	// PLACEHOLDER until the per-player "seen" save (H7): same list for every player.
	const UWB_CosmeticCatalog* Catalog = Piece ? GetCosmeticCatalog() : nullptr;
	return Catalog && Catalog->PlaceholderNewPieces.Contains(Piece);
}

bool UWB_CosmeticLibrary::GetBallStats(const UWB_BallType* Ball, FWB_BallStats& OutStats)
{
	using namespace WB_CosmeticLibrary_Private;

	OutStats = FWB_BallStats();
	const UWB_CosmeticCatalog* Catalog = GetCosmeticCatalog();
	if (!Ball || !Catalog)
	{
		return false;
	}
	const UClass* BallClass = Ball->BallClass.LoadSynchronous();
	if (!BallClass)
	{
		UE_LOG(LogWBCosmetic, Warning, TEXT("GetBallStats: %s has no Ball Class."), *Ball->GetName());
		return false;
	}
	const UWB_PhysicsProfile* Profile = IWB_ImpactSourceInterface::GetProfileOf(BallClass->GetDefaultObject());
	if (!Profile)
	{
		UE_LOG(LogWBCosmetic, Warning, TEXT("GetBallStats: %s gives no physics profile (UWB_ImpactSourceInterface)."), *BallClass->GetName());
		return false;
	}

	OutStats.MassKg = static_cast<float>(Profile->MassKg);
	OutStats.Restitution = Profile->PhysicalMaterial ? Profile->PhysicalMaterial->Restitution : 0.f;
	OutStats.DamageMultiplier = static_cast<float>(Profile->DamageMultiplier);
	OutStats.WeightFill = GetFill(OutStats.MassKg, Catalog->WeightRange);
	OutStats.BounceFill = GetFill(OutStats.Restitution, Catalog->BounceRange);
	OutStats.BreakageFill = GetFill(OutStats.DamageMultiplier, Catalog->BreakageRange);
	return true;
}

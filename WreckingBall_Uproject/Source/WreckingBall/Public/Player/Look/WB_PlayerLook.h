#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "WB_PlayerLook.generated.h"

/**
 * Look of a player (devis fondations-hub, D6): what his character wears. It belongs to the player (saved on his machine, held by his
 * AWB_PlayerState) and is applied to the character he controls by UWB_CharacterLookComponent; the character stores nothing.
 * Minimal in H0: a format version and an extensible list of pieces. The real content comes with the Cosmetic station (H7);
 * Version lets the save game migrate an older look.
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_PlayerLook
{
	GENERATED_BODY()

	/** Format version of this look, for the save game migration. Raise it when the meaning of Pieces changes (H7). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	int32 Version = 1;

	/** Pieces worn by the character, one Gameplay Tag per piece (for example a top, a hat, a skin). Empty: the default character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	TArray<FGameplayTag> Pieces;

	bool operator==(const FWB_PlayerLook& Other) const { return Version == Other.Version && Pieces == Other.Pieces; }
	bool operator!=(const FWB_PlayerLook& Other) const { return !(*this == Other); }
};

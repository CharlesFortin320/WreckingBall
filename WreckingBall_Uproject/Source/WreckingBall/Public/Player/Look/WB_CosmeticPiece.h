#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WB_CosmeticPiece.generated.h"

class UMaterialInterface;
class USkeletalMesh;
class UStaticMesh;
class UTexture2D;

/** Where the color of a cosmetic piece comes from (HM-20: no color choice by the player). */
UENUM(BlueprintType)
enum class EWB_CosmeticColorMode : uint8
{
	/** The piece keeps the colors of its own materials. */
	Fixed UMETA(DisplayName = "Fixed"),
	/** The tinted material slots take the color of the player: his P1-P4 color in the hub, his team color in a match. */
	PlayerColor UMETA(DisplayName = "Player Color (team color in match)"),
};

/**
 * One cosmetic piece (devis main-menu-hub lot C, H7): a top, a pair of shoes, a hat, a skin... One DA_Cosmetic_<Slot>_<Name> per piece,
 * listed in the cosmetic catalog (UWB_CosmeticCatalog). A player wears at most one piece per slot; his look (FWB_PlayerLook) keeps the PieceTag
 * of each worn piece. The mesh and color settings are read by UWB_CharacterLookComponent when the dressing of the character is built (H7).
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Cosmetic"))
class WRECKINGBALL_API UWB_CosmeticPiece : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ---- Identity ----

	/** Name of the piece shown in the Cosmetic station. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Identity")
	FText DisplayName;

	/** Slot (category) of the piece: the tab of the Cosmetic station it shows in. A player wears one piece per slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Identity", meta = (Categories = "Cosmetic.Slot"))
	FGameplayTag SlotTag;

	/** Unique id of the piece, saved in the look of the players (FWB_PlayerLook.Pieces). Never rename it once shipped: saves would lose the piece. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Identity", meta = (Categories = "Cosmetic.Piece"))
	FGameplayTag PieceTag;

	/** Optional type of the piece inside its slot (t-shirt, hoodie, cap...), for sorting, filters and later rules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Identity", meta = (Categories = "Cosmetic.Type"))
	FGameplayTag TypeTag;

	/** Order of the piece in its tab, smaller first. Equal values keep the order of the catalog. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Identity")
	int32 SortOrder = 0;

	// ---- Unlock ----

	/** The piece is available from the start. Off: locked until the player finds it in a map (later chantier); shown with a lock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Unlock")
	bool bUnlockedByDefault = true;

	// ---- Icon ----

	/** Icon of the piece in the Cosmetic station, captured by WB Tools (UI Captures) once the piece has a mesh. Empty: the provisional icon of its slot is shown, tinted with Placeholder Icon Color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Icon")
	TObjectPtr<UTexture2D> Icon;

	/** Tint of the provisional slot icon while Icon is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Icon")
	FLinearColor PlaceholderIconColor = FLinearColor::White;

	// ---- Mesh (dressing of the character, H7) ----

	/** Skinned piece that follows the body (top, bottom, shoes): added on the character and driven by its skeleton. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Mesh")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	/** Rigid piece attached to a socket of the character (hat, glasses). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Mesh")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	/** Socket of the character skeleton that Static Mesh is attached to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Mesh")
	FName AttachSocket;

	/** Material put on the body of the character instead of a mesh (skin, face). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Mesh")
	TSoftObjectPtr<UMaterialInterface> BodyMaterial;

	/** Material slot of the character body that Body Material replaces. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Mesh")
	FName BodyMaterialSlot;

	// ---- Color ----

	/** Where the color of the piece comes from. HM-20: the player never picks a color; in a match the piece takes his team color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Color")
	EWB_CosmeticColorMode ColorMode = EWB_CosmeticColorMode::Fixed;

	/** Material slots of the piece tinted with the player color. Empty: every slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Color", meta = (EditCondition = "ColorMode == EWB_CosmeticColorMode::PlayerColor"))
	TArray<FName> TintedMaterialSlots;

	/** Vector parameter of the tinted materials that receives the player color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Color", meta = (EditCondition = "ColorMode == EWB_CosmeticColorMode::PlayerColor"))
	FName TintParameterName = TEXT("TintColor");
};

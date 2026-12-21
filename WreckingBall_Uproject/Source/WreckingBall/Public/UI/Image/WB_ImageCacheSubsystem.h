#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WB_ImageCacheSubsystem.generated.h"

class UTexture;

/**
 * Identity of a generated image (devis ui-match, lot 5c): what it shows, whose it is and which variant.
 * The content itself is tracked by a content hash stored with the image: same key + same hash = the image is still right.
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_ImageKey
{
	GENERATED_BODY()

	/** Kind of image (Image.Portrait.Bust...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Image", meta = (Categories = "Image"))
	FGameplayTag Kind;

	/** Owner of the image: online id of the player, else a local id (bot name, player id). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Image")
	FString Owner;

	/** Variant of the same image (for example the side a portrait faces). None: a single variant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Image")
	FName Variant;

	bool IsValid() const { return Kind.IsValid() && !Owner.IsEmpty(); }
	FString ToString() const { return FString::Printf(TEXT("%s|%s|%s"), *Kind.ToString(), *Owner, *Variant.ToString()); }

	bool operator==(const FWB_ImageKey& Other) const { return Kind == Other.Kind && Owner == Other.Owner && Variant == Other.Variant; }
	bool operator!=(const FWB_ImageKey& Other) const { return !(*this == Other); }
	friend uint32 GetTypeHash(const FWB_ImageKey& Key) { return HashCombine(HashCombine(GetTypeHash(Key.Kind), GetTypeHash(Key.Owner)), GetTypeHash(Key.Variant)); }
};

/** One image of the cache. */
USTRUCT()
struct FWB_CachedImage
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UTexture> Image = nullptr;

	/** Hash of what the image was made from (look, team, studio version...). */
	UPROPERTY()
	int32 ContentHash = 0;

	/** Last time the image was stored or read (platform seconds), for the eviction of the oldest images. */
	double LastUsedTime = 0.0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnImageStored, const FWB_ImageKey&, Key, UTexture*, Image);

/**
 * Generated images of this machine (devis ui-match, lot 5c): portraits today, other images later (avatars, logos...).
 * Each image is stored under a key (kind, owner, variant) with the hash of what it was made from; a producer compares that hash
 * with the current one to know when to make it again (an online player who changed his look gets a new image at the next encounter).
 * Lives in the game instance: the images survive the travels between the hub and the matches. Memory only (a disk cache can come later).
 * Size: Project Settings > Game > Wrecking Ball UI > Image Cache Max Images; the least recently used images go first.
 */
UCLASS()
class WRECKINGBALL_API UWB_ImageCacheSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Image cache of the game instance of WorldContextObject. None outside a game. */
	UFUNCTION(BlueprintPure, Category = "UI|Image", meta = (WorldContext = "WorldContextObject"))
	static UWB_ImageCacheSubsystem* GetImageCache(const UObject* WorldContextObject);

	/** Image stored under Key, with the hash of its content in OutContentHash. None (and hash 0) when there is none. */
	UFUNCTION(BlueprintCallable, Category = "UI|Image")
	UTexture* FindImage(const FWB_ImageKey& Key, int32& OutContentHash);

	/** True when Key has an image made from ContentHash (nothing to make again). */
	UFUNCTION(BlueprintPure, Category = "UI|Image")
	bool HasCurrentImage(const FWB_ImageKey& Key, int32 ContentHash) const;

	/** Stores Image under Key (replaces the old one) and fires OnImageStored. Refused, with a warning, without a valid key or image. */
	UFUNCTION(BlueprintCallable, Category = "UI|Image")
	void StoreImage(const FWB_ImageKey& Key, int32 ContentHash, UTexture* Image);

	/** Removes the image of Key. */
	UFUNCTION(BlueprintCallable, Category = "UI|Image")
	void RemoveImage(const FWB_ImageKey& Key);

	/** Number of images in the cache. */
	UFUNCTION(BlueprintPure, Category = "UI|Image")
	int32 GetImageCount() const { return Images.Num(); }

	/** Fires after StoreImage. */
	UPROPERTY(BlueprintAssignable, Category = "UI|Image")
	FWB_OnImageStored OnImageStored;

private:
	/** Removes the least recently used images above the limit of the project settings. */
	void Trim();

	UPROPERTY()
	TMap<FWB_ImageKey, FWB_CachedImage> Images;
};

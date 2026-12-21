#include "UI/Image/WB_ImageCacheSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "UI/Kit/WB_UIPalette.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_ImageCacheSubsystem)

DEFINE_LOG_CATEGORY_STATIC(LogWBImage, Log, All);

UWB_ImageCacheSubsystem* UWB_ImageCacheSubsystem::GetImageCache(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UWB_ImageCacheSubsystem>() : nullptr;
}

UTexture* UWB_ImageCacheSubsystem::FindImage(const FWB_ImageKey& Key, int32& OutContentHash)
{
	FWB_CachedImage* Entry = Images.Find(Key);
	if (!Entry || !Entry->Image)
	{
		OutContentHash = 0;
		return nullptr;
	}
	Entry->LastUsedTime = FPlatformTime::Seconds();
	OutContentHash = Entry->ContentHash;
	return Entry->Image;
}

bool UWB_ImageCacheSubsystem::HasCurrentImage(const FWB_ImageKey& Key, int32 ContentHash) const
{
	const FWB_CachedImage* Entry = Images.Find(Key);
	return Entry && Entry->Image && Entry->ContentHash == ContentHash;
}

void UWB_ImageCacheSubsystem::StoreImage(const FWB_ImageKey& Key, int32 ContentHash, UTexture* Image)
{
	if (!Key.IsValid() || !Image)
	{
		UE_LOG(LogWBImage, Warning, TEXT("StoreImage refused: the key (%s) needs a kind and an owner, and the image must be set."), *Key.ToString());
		return;
	}
	FWB_CachedImage& Entry = Images.FindOrAdd(Key);
	Entry.Image = Image;
	Entry.ContentHash = ContentHash;
	Entry.LastUsedTime = FPlatformTime::Seconds();
	Trim();
	OnImageStored.Broadcast(Key, Image);
}

void UWB_ImageCacheSubsystem::RemoveImage(const FWB_ImageKey& Key)
{
	Images.Remove(Key);
}

void UWB_ImageCacheSubsystem::Trim()
{
	const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
	const int32 MaxImages = FMath::Max(1, Settings ? Settings->ImageCacheMaxImages : 1);
	while (Images.Num() > MaxImages)
	{
		const FWB_ImageKey* Oldest = nullptr;
		double OldestTime = TNumericLimits<double>::Max();
		for (const TPair<FWB_ImageKey, FWB_CachedImage>& Pair : Images)
		{
			if (Pair.Value.LastUsedTime < OldestTime)
			{
				OldestTime = Pair.Value.LastUsedTime;
				Oldest = &Pair.Key;
			}
		}
		if (!Oldest)
		{
			break;
		}
		const FWB_ImageKey Removed = *Oldest;
		Images.Remove(Removed);
	}
}

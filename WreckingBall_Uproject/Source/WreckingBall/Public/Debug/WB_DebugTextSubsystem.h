#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "WB_DebugTextSubsystem.generated.h"

class APlayerController;
class UCanvas;

/**
 * Debug text in the world that stays on its actor when the camera constrains its aspect ratio (16:9 with black bars).
 * Use DrawDebugText instead of DrawDebugString: in UE 5.8 the engine places debug strings with the size of the whole window while the
 * image is the constrained rectangle, so they drift away from their actor (more the farther from the screen center).
 * Drawn through the "Game" debug draw service of the game and PIE viewports. Compiled out with the other debug draws (Shipping).
 * Overhead channels (Debug.Overhead.*): each source of text above a character writes in its channel (DrawChannelText). The texts of one character
 * are stacked from the highest one asked, one above the other, and a channel can be hidden (AI Inspector Overhead menu, WB.Debug.Overhead, presets).
 */
UCLASS()
class WRECKINGBALL_API UWB_DebugTextSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Draws Text at Location, centered, for Duration seconds (0 or less: this frame only; call it every frame).
	 * BaseActor set: Location is an offset from the actor location, and the text follows the actor (removed when the actor is destroyed).
	 * Same use as Draw Debug String, but correct with a constrained aspect ratio. Development only: does nothing in Shipping.
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug", meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AdvancedDisplay = "bDrawShadow,FontScale"))
	static void DrawDebugText(const UObject* WorldContextObject, FVector Location, const FString& Text, AActor* BaseActor = nullptr,
		FLinearColor Color = FLinearColor::White, float Duration = 0.f, bool bDrawShadow = true, float FontScale = 1.f);

	/**
	 * C++ entry of the overhead texts: draws Text above BaseActor (Offset from its location) in Channel (Debug.Overhead.*), for Duration seconds
	 * (0 or less: this frame only). Nothing is drawn while Channel is hidden. The texts of one character are stacked, never on top of each other.
	 */
	static void DrawChannelText(const UObject* WorldContextObject, const FGameplayTag& Channel, const AActor* BaseActor, FVector Offset, const FString& Text,
		FLinearColor Color = FLinearColor::White, float Duration = 0.f, float FontScale = 1.f, bool bDrawShadow = true);

	/** Hides or shows an overhead channel (Debug.Overhead.*) in this Play. The source still runs; only its text is not drawn. */
	UFUNCTION(BlueprintCallable, Category = "Debug|Overhead", meta = (WorldContext = "WorldContextObject", DevelopmentOnly, Categories = "Debug.Overhead"))
	static void SetOverheadChannelHidden(const UObject* WorldContextObject, FGameplayTag Channel, bool bHidden);

	/** Replaces every hidden overhead channel of this Play (the WB Tools give the saved ones at each Play). */
	UFUNCTION(BlueprintCallable, Category = "Debug|Overhead", meta = (WorldContext = "WorldContextObject", DevelopmentOnly, Categories = "Debug.Overhead"))
	static void SetHiddenOverheadChannels(const UObject* WorldContextObject, const FGameplayTagContainer& Hidden);

	/** Overhead channels hidden in this Play. */
	UFUNCTION(BlueprintPure, Category = "Debug|Overhead", meta = (WorldContext = "WorldContextObject"))
	static FGameplayTagContainer GetHiddenOverheadChannels(const UObject* WorldContextObject);

	/** True when Channel is hidden in this Play. */
	UFUNCTION(BlueprintPure, Category = "Debug|Overhead", meta = (WorldContext = "WorldContextObject", Categories = "Debug.Overhead"))
	static bool IsOverheadChannelHidden(const UObject* WorldContextObject, FGameplayTag Channel);

	/** Every overhead channel (children of Debug.Overhead), in stacking order: the first one is the lowest above the head. */
	UFUNCTION(BlueprintPure, Category = "Debug|Overhead")
	static TArray<FGameplayTag> GetOverheadChannels();

	/** True when Channel was asked for a text in the last second (shown or hidden): its source is on. */
	UFUNCTION(BlueprintPure, Category = "Debug|Overhead", meta = (WorldContext = "WorldContextObject", Categories = "Debug.Overhead"))
	static bool IsOverheadChannelActive(const UObject* WorldContextObject, FGameplayTag Channel);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FDebugTextEntry
	{
		FString Text;
		FVector Location = FVector::ZeroVector;
		TWeakObjectPtr<const AActor> BaseActor;
		bool bHasBaseActor = false;
		FColor Color = FColor::White;
		float FontScale = 1.f;
		bool bDrawShadow = true;
		/** World time after which the entry is removed (Duration > 0). */
		double ExpireTime = 0.0;
		/** Frame the entry was added on: a one-frame entry (Duration <= 0) only draws on that frame. */
		uint64 Frame = 0;
		bool bOneFrame = true;
		/** Overhead channel (empty: a free text, never hidden). */
		FGameplayTag Channel;
	};

	static UWB_DebugTextSubsystem* Get(const UObject* WorldContextObject);
	void AddEntry(const FVector& Location, const FString& Text, const AActor* BaseActor, const FLinearColor& Color, float Duration, bool bDrawShadow,
		float FontScale, const FGameplayTag& Channel);

	TArray<FDebugTextEntry> Entries;
	FGameplayTagContainer HiddenChannels;
	/** World time of the last text asked in each channel (IsOverheadChannelActive). */
	TMap<FGameplayTag, double> ChannelLastAsked;
	FDelegateHandle DrawHandle;

	void Draw(UCanvas* Canvas, APlayerController* PlayerController);
};

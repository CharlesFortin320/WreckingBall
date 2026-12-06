#include "Debug/WB_DebugTextSubsystem.h"

#include "CanvasItem.h"
#include "Debug/DebugDrawService.h"
#include "Debug/WB_DebugTextTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagsManager.h"
#include "HAL/IConsoleManager.h"
#include "SceneView.h"

namespace WBDebugText
{
	/** A channel counts as active this long after its last text (technical: longer than the slowest refresh of a source). */
	constexpr double ActiveWindow = 1.0;
	/** Pixels between two stacked texts (technical). */
	constexpr float StackGap = 2.f;
}

UWB_DebugTextSubsystem* UWB_DebugTextSubsystem::Get(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UWB_DebugTextSubsystem>() : nullptr;
}

void UWB_DebugTextSubsystem::DrawDebugText(const UObject* WorldContextObject, FVector Location, const FString& Text, AActor* BaseActor,
	FLinearColor Color, float Duration, bool bDrawShadow, float FontScale)
{
#if ENABLE_DRAW_DEBUG
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return;
	}
	UWB_DebugTextSubsystem* Subsystem = World->GetSubsystem<UWB_DebugTextSubsystem>();
	if (!Subsystem)
	{
		// Editor worlds (no game viewport): the engine debug string is fine there.
		DrawDebugString(World, Location, Text, BaseActor, Color.ToFColor(true), Duration, bDrawShadow, FontScale);
		return;
	}
	Subsystem->AddEntry(Location, Text, BaseActor, Color, Duration, bDrawShadow, FontScale, FGameplayTag());
#endif
}

void UWB_DebugTextSubsystem::DrawChannelText(const UObject* WorldContextObject, const FGameplayTag& Channel, const AActor* BaseActor, FVector Offset,
	const FString& Text, FLinearColor Color, float Duration, float FontScale, bool bDrawShadow)
{
#if ENABLE_DRAW_DEBUG
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return;
	}
	UWB_DebugTextSubsystem* Subsystem = World->GetSubsystem<UWB_DebugTextSubsystem>();
	if (!Subsystem)
	{
		DrawDebugString(World, Offset, Text, const_cast<AActor*>(BaseActor), Color.ToFColor(true), Duration, bDrawShadow, FontScale);
		return;
	}
	Subsystem->AddEntry(Offset, Text, BaseActor, Color, Duration, bDrawShadow, FontScale, Channel);
#endif
}

void UWB_DebugTextSubsystem::AddEntry(const FVector& Location, const FString& Text, const AActor* BaseActor, const FLinearColor& Color, float Duration,
	bool bDrawShadow, float FontScale, const FGameplayTag& Channel)
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (Channel.IsValid())
	{
		ChannelLastAsked.Add(Channel, World->GetTimeSeconds());
		if (HiddenChannels.HasTagExact(Channel))
		{
			return;
		}
	}
	FDebugTextEntry& Entry = Entries.AddDefaulted_GetRef();
	Entry.Text = Text;
	Entry.Location = Location;
	Entry.BaseActor = BaseActor;
	Entry.bHasBaseActor = BaseActor != nullptr;
	Entry.Color = Color.ToFColor(true);
	Entry.FontScale = FontScale;
	Entry.bDrawShadow = bDrawShadow;
	Entry.bOneFrame = Duration <= 0.f;
	Entry.ExpireTime = World->GetTimeSeconds() + Duration;
	Entry.Frame = GFrameCounter;
	Entry.Channel = Channel;
}

// ---- Overhead channels ----

void UWB_DebugTextSubsystem::SetOverheadChannelHidden(const UObject* WorldContextObject, FGameplayTag Channel, bool bHidden)
{
	UWB_DebugTextSubsystem* Subsystem = Get(WorldContextObject);
	if (!Subsystem || !Channel.IsValid())
	{
		return;
	}
	if (bHidden)
	{
		Subsystem->HiddenChannels.AddTag(Channel);
	}
	else
	{
		Subsystem->HiddenChannels.RemoveTag(Channel);
	}
}

void UWB_DebugTextSubsystem::SetHiddenOverheadChannels(const UObject* WorldContextObject, const FGameplayTagContainer& Hidden)
{
	if (UWB_DebugTextSubsystem* Subsystem = Get(WorldContextObject))
	{
		Subsystem->HiddenChannels = Hidden;
	}
}

FGameplayTagContainer UWB_DebugTextSubsystem::GetHiddenOverheadChannels(const UObject* WorldContextObject)
{
	const UWB_DebugTextSubsystem* Subsystem = Get(WorldContextObject);
	return Subsystem ? Subsystem->HiddenChannels : FGameplayTagContainer();
}

bool UWB_DebugTextSubsystem::IsOverheadChannelHidden(const UObject* WorldContextObject, FGameplayTag Channel)
{
	const UWB_DebugTextSubsystem* Subsystem = Get(WorldContextObject);
	return Subsystem && Subsystem->HiddenChannels.HasTagExact(Channel);
}

TArray<FGameplayTag> UWB_DebugTextSubsystem::GetOverheadChannels()
{
	// Stacking order: the AI labels sit on the head, then the coordinator, the field layout, the brains, the player state on top.
	return { WBTags::Debug_Overhead_AILabel, WBTags::Debug_Overhead_Role, WBTags::Debug_Overhead_Band, WBTags::Debug_Overhead_Brain,
		WBTags::Debug_Overhead_Goalkeeper, WBTags::Debug_Overhead_State };
}

bool UWB_DebugTextSubsystem::IsOverheadChannelActive(const UObject* WorldContextObject, FGameplayTag Channel)
{
	const UWB_DebugTextSubsystem* Subsystem = Get(WorldContextObject);
	const UWorld* World = Subsystem ? Subsystem->GetWorld() : nullptr;
	const double* Last = Subsystem ? Subsystem->ChannelLastAsked.Find(Channel) : nullptr;
	return World && Last && World->GetTimeSeconds() - *Last <= WBDebugText::ActiveWindow;
}

// ---- Life ----

bool UWB_DebugTextSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UWB_DebugTextSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
#if ENABLE_DRAW_DEBUG
	DrawHandle = UDebugDrawService::Register(TEXT("Game"), FDebugDrawDelegate::CreateUObject(this, &UWB_DebugTextSubsystem::Draw));
#endif
}

void UWB_DebugTextSubsystem::Deinitialize()
{
#if ENABLE_DRAW_DEBUG
	UDebugDrawService::Unregister(DrawHandle);
	DrawHandle.Reset();
#endif
	Entries.Reset();
	Super::Deinitialize();
}

void UWB_DebugTextSubsystem::Draw(UCanvas* Canvas, APlayerController* PlayerController)
{
#if ENABLE_DRAW_DEBUG
	// The service calls every registered world for every viewport: only draw in our own world's viewport.
	const UWorld* World = GetWorld();
	if (!Canvas || !Canvas->SceneView || !PlayerController || !World || PlayerController->GetWorld() != World)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	Entries.RemoveAll([Now](const FDebugTextEntry& Entry)
	{
		const bool bExpired = Entry.bOneFrame ? Entry.Frame != GFrameCounter : Now > Entry.ExpireTime;
		return bExpired || (Entry.bHasBaseActor && !Entry.BaseActor.IsValid());
	});

	// The debug canvas is moved to the image origin but keeps the window size (ClipX, ClipY), so UCanvas::Project is wrong when the
	// camera constrains its aspect ratio. WorldToPixel uses the image rectangle; minus its origin, it is in canvas space (pixels).
	const FSceneView* View = Canvas->SceneView;
	const FVector2D ViewOrigin(View->UnscaledViewRect.Min);
	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	if (!Font)
	{
		return;
	}
	auto Project = [View, &ViewOrigin](const FVector& WorldLocation, FVector2D& OutPosition)
	{
		FVector2D Pixel;
		if (View->WorldToScreen(WorldLocation).W <= 0.f || !View->WorldToPixel(WorldLocation, Pixel))
		{
			return false;
		}
		OutPosition = Pixel - ViewOrigin;
		return true;
	};
	auto DrawText = [Canvas, Font](const FDebugTextEntry& Entry, const FVector2D& Position, bool bCentreY)
	{
		FCanvasTextItem Item(Position, FText::FromString(Entry.Text), Font, FLinearColor(Entry.Color));
		Item.Scale = FVector2D(Entry.FontScale);
		Item.bCentreX = true;
		Item.bCentreY = bCentreY;
		if (Entry.bDrawShadow)
		{
			Item.EnableShadow(FLinearColor::Black);
		}
		Canvas->DrawItem(Item);
	};

	// Texts of one character: stacked. Free texts: at their own place.
	TMap<const AActor*, TArray<const FDebugTextEntry*>> Stacks;
	for (const FDebugTextEntry& Entry : Entries)
	{
		if (Entry.Channel.IsValid() && HiddenChannels.HasTagExact(Entry.Channel))
		{
			continue;
		}
		const AActor* Base = Entry.BaseActor.Get();
		if (Base)
		{
			Stacks.FindOrAdd(Base).Add(&Entry);
			continue;
		}
		FVector2D Position;
		if (Project(Entry.Location, Position))
		{
			DrawText(Entry, Position, true);
		}
	}

	const TArray<FGameplayTag> Order = GetOverheadChannels();
	const float LineHeight = static_cast<float>(Font->GetMaxCharHeight());
	for (TPair<const AActor*, TArray<const FDebugTextEntry*>>& Stack : Stacks)
	{
		// One text per channel: the newest (a source redraws its text before the previous copy expires).
		TArray<const FDebugTextEntry*> Shown;
		TMap<FGameplayTag, int32> ChannelSlot;
		float AnchorHeight = -UE_BIG_NUMBER;
		for (const FDebugTextEntry* Entry : Stack.Value)
		{
			AnchorHeight = FMath::Max(AnchorHeight, static_cast<float>(Entry->Location.Z));
			if (Entry->Channel.IsValid())
			{
				if (const int32* Slot = ChannelSlot.Find(Entry->Channel))
				{
					if (Shown[*Slot]->Frame <= Entry->Frame)
					{
						Shown[*Slot] = Entry;
					}
					continue;
				}
				ChannelSlot.Add(Entry->Channel, Shown.Num());
			}
			Shown.Add(Entry);
		}
		Shown.StableSort([&Order](const FDebugTextEntry& A, const FDebugTextEntry& B)
		{
			const int32 IndexA = A.Channel.IsValid() ? Order.IndexOfByKey(A.Channel) : INDEX_NONE;
			const int32 IndexB = B.Channel.IsValid() ? Order.IndexOfByKey(B.Channel) : INDEX_NONE;
			return (IndexA == INDEX_NONE ? MAX_int32 : IndexA) < (IndexB == INDEX_NONE ? MAX_int32 : IndexB);
		});

		// From the highest height asked, the first text of the order at the bottom, the next ones above it.
		FVector2D Anchor;
		if (!Project(Stack.Key->GetActorLocation() + FVector(0.f, 0.f, AnchorHeight), Anchor))
		{
			continue;
		}
		float Bottom = static_cast<float>(Anchor.Y);
		for (const FDebugTextEntry* Entry : Shown)
		{
			int32 Lines = 1;
			for (const TCHAR Character : Entry->Text)
			{
				Lines += Character == TEXT('\n') ? 1 : 0;
			}
			const float Height = LineHeight * Entry->FontScale * Lines;
			DrawText(*Entry, FVector2D(Anchor.X, Bottom - Height), false);
			Bottom -= Height + WBDebugText::StackGap;
		}
	}
#endif
}

// ---- Console ----

#if !UE_BUILD_SHIPPING
namespace
{
	FAutoConsoleCommandWithWorldAndArgs GDebugOverheadCommand(
		TEXT("WB.Debug.Overhead"),
		TEXT("Shows (1) or hides (0) a channel of the texts above the characters: WB.Debug.Overhead <AILabel|Role|Band|Brain|Goalkeeper|State|all> <0|1>. No argument: lists the channels."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const TArray<FGameplayTag> Channels = UWB_DebugTextSubsystem::GetOverheadChannels();
			if (Args.Num() < 2)
			{
				for (const FGameplayTag& Channel : Channels)
				{
					UE_LOG(LogTemp, Display, TEXT("%s: %s%s"), *Channel.ToString(), UWB_DebugTextSubsystem::IsOverheadChannelHidden(World, Channel) ? TEXT("hidden") : TEXT("shown"),
						UWB_DebugTextSubsystem::IsOverheadChannelActive(World, Channel) ? TEXT(" (source on)") : TEXT(""));
				}
				return;
			}
			const bool bShow = FCString::Atoi(*Args[1]) != 0;
			bool bFound = false;
			for (const FGameplayTag& Channel : Channels)
			{
				if (Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase) || Channel.ToString().EndsWith(FString(TEXT(".")) + Args[0], ESearchCase::IgnoreCase))
				{
					UWB_DebugTextSubsystem::SetOverheadChannelHidden(World, Channel, !bShow);
					bFound = true;
				}
			}
			if (!bFound)
			{
				UE_LOG(LogTemp, Warning, TEXT("WB.Debug.Overhead: unknown channel %s."), *Args[0]);
			}
		}));
}
#endif

#include "Session/Profile/WB_ProfileSubsystem.h"

#include "Ball/Type/WB_BallType.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/Profile/WB_ProfileSaveGame.h"
#include "Session/WB_SessionRulesData.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBProfile, Log, All);

namespace WB_Profile
{
	/** Save slot of the local profile (one per machine). */
	const TCHAR* SlotName = TEXT("WB_Profile");
	constexpr int32 UserIndex = 0;
}

void UWB_ProfileSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadOrCreate();
}

void UWB_ProfileSubsystem::Deinitialize()
{
	WriteToDisk();
	Super::Deinitialize();
}

void UWB_ProfileSubsystem::LoadOrCreate()
{
	if (UGameplayStatics::DoesSaveGameExist(WB_Profile::SlotName, WB_Profile::UserIndex))
	{
		SaveGame = Cast<UWB_ProfileSaveGame>(UGameplayStatics::LoadGameFromSlot(WB_Profile::SlotName, WB_Profile::UserIndex));
		if (!SaveGame)
		{
			UE_LOG(LogWBProfile, Warning, TEXT("The profile save %s could not be read: a new one is created."), WB_Profile::SlotName);
		}
	}
	const bool bCreated = !SaveGame;
	if (bCreated)
	{
		SaveGame = Cast<UWB_ProfileSaveGame>(UGameplayStatics::CreateSaveGameObject(UWB_ProfileSaveGame::StaticClass()));
	}
	FillMissingEntries();
	if (bCreated)
	{
		WriteToDisk();
	}
	UE_LOG(LogWBProfile, Log, TEXT("Profile %s (save version %d)."), bCreated ? TEXT("created") : TEXT("loaded"), SaveGame->SaveVersion);
}

void UWB_ProfileSubsystem::FillMissingEntries() const
{
	const int32 Count = UWB_LocalPlayersSubsystem::MaxLocalSlots;
	if (SaveGame->LocalPlayerLooks.Num() < Count)
	{
		const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
		const FWB_PlayerLook DefaultLook = Rules ? Rules->DefaultPlayerLook : FWB_PlayerLook();
		while (SaveGame->LocalPlayerLooks.Num() < Count)
		{
			SaveGame->LocalPlayerLooks.Add(DefaultLook);
		}
	}
	SaveGame->LocalPlayerBalls.SetNum(FMath::Max(SaveGame->LocalPlayerBalls.Num(), Count));
}

void UWB_ProfileSubsystem::WriteToDisk() const
{
	if (SaveGame && !UGameplayStatics::SaveGameToSlot(SaveGame, WB_Profile::SlotName, WB_Profile::UserIndex))
	{
		UE_LOG(LogWBProfile, Warning, TEXT("The profile save %s could not be written."), WB_Profile::SlotName);
	}
}

bool UWB_ProfileSubsystem::IsValidIndex(int32 LocalIndex) const
{
	if (SaveGame && SaveGame->LocalPlayerLooks.IsValidIndex(LocalIndex))
	{
		return true;
	}
	UE_LOG(LogWBProfile, Warning, TEXT("Profile: local index %d is out of range (0 = P1)."), LocalIndex);
	return false;
}

FWB_PlayerLook UWB_ProfileSubsystem::GetLocalPlayerLook(int32 LocalIndex) const
{
	return IsValidIndex(LocalIndex) ? SaveGame->LocalPlayerLooks[LocalIndex] : FWB_PlayerLook();
}

void UWB_ProfileSubsystem::SetLocalPlayerLook(int32 LocalIndex, const FWB_PlayerLook& Look)
{
	if (!IsValidIndex(LocalIndex) || SaveGame->LocalPlayerLooks[LocalIndex] == Look)
	{
		return;
	}
	SaveGame->LocalPlayerLooks[LocalIndex] = Look;
	WriteToDisk();
	OnLocalProfileChanged.Broadcast(LocalIndex);
}

UWB_BallType* UWB_ProfileSubsystem::GetLocalPlayerBall(int32 LocalIndex) const
{
	return IsValidIndex(LocalIndex) && SaveGame->LocalPlayerBalls.IsValidIndex(LocalIndex) ? SaveGame->LocalPlayerBalls[LocalIndex].LoadSynchronous() : nullptr;
}

void UWB_ProfileSubsystem::SetLocalPlayerBall(int32 LocalIndex, UWB_BallType* Ball)
{
	if (!IsValidIndex(LocalIndex) || SaveGame->LocalPlayerBalls[LocalIndex].Get() == Ball)
	{
		return;
	}
	SaveGame->LocalPlayerBalls[LocalIndex] = Ball;
	WriteToDisk();
	OnLocalProfileChanged.Broadcast(LocalIndex);
}

void UWB_ProfileSubsystem::ResetProfile()
{
	UGameplayStatics::DeleteGameInSlot(WB_Profile::SlotName, WB_Profile::UserIndex);
	SaveGame = nullptr;
	LoadOrCreate();
	for (int32 LocalIndex = 0; LocalIndex < SaveGame->LocalPlayerLooks.Num(); ++LocalIndex)
	{
		OnLocalProfileChanged.Broadcast(LocalIndex);
	}
}

void UWB_ProfileSubsystem::LogProfile() const
{
	if (!SaveGame)
	{
		return;
	}
	UE_LOG(LogWBProfile, Display, TEXT("Profile %s, save version %d:"), WB_Profile::SlotName, SaveGame->SaveVersion);
	for (int32 LocalIndex = 0; LocalIndex < SaveGame->LocalPlayerLooks.Num(); ++LocalIndex)
	{
		const FWB_PlayerLook& Look = SaveGame->LocalPlayerLooks[LocalIndex];
		FString Pieces;
		for (const FGameplayTag& Piece : Look.Pieces)
		{
			Pieces += TEXT(" ") + Piece.ToString();
		}
		const FString Ball = SaveGame->LocalPlayerBalls.IsValidIndex(LocalIndex) && !SaveGame->LocalPlayerBalls[LocalIndex].IsNull()
			? SaveGame->LocalPlayerBalls[LocalIndex].GetAssetName() : FString(TEXT("none"));
		UE_LOG(LogWBProfile, Display, TEXT("  P%d: look v%d, pieces:%s, ball: %s"), LocalIndex + 1, Look.Version, Pieces.IsEmpty() ? TEXT(" none") : *Pieces, *Ball);
	}
}

namespace WB_ProfileConsole
{
	UWB_ProfileSubsystem* GetSubsystem(UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		UWB_ProfileSubsystem* Subsystem = GameInstance ? GameInstance->GetSubsystem<UWB_ProfileSubsystem>() : nullptr;
		if (!Subsystem)
		{
			UE_LOG(LogWBProfile, Warning, TEXT("No game running: start a Play first."));
		}
		return Subsystem;
	}

	FAutoConsoleCommandWithWorld GDumpCommand(
		TEXT("WB.Profile.Dump"),
		TEXT("Writes the local profile save (look and starting ball of P1-P4) to the log."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (const UWB_ProfileSubsystem* Subsystem = GetSubsystem(World))
			{
				Subsystem->LogProfile();
			}
		}));

	FAutoConsoleCommandWithWorld GResetCommand(
		TEXT("WB.Profile.Reset"),
		TEXT("Deletes the local profile save and starts again from DefaultPlayerLook (DA_SessionRules_Default)."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UWB_ProfileSubsystem* Subsystem = GetSubsystem(World))
			{
				Subsystem->ResetProfile();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GSetLookDebugCommand(
		TEXT("WB.Profile.SetLookDebug"),
		TEXT("Saves a look preset for a local player and sends it to the server. WB.Profile.SetLookDebug <1-4> <preset index in BotLookPresets of DA_SessionRules_Default>."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_ProfileSubsystem* Subsystem = GetSubsystem(World);
			const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
			if (!Subsystem || !Rules || Args.Num() < 2)
			{
				UE_LOG(LogWBProfile, Display, TEXT("WB.Profile.SetLookDebug <1-4> <preset index>"));
				return;
			}
			const int32 PresetIndex = FCString::Atoi(*Args[1]);
			if (!Rules->BotLookPresets.IsValidIndex(PresetIndex))
			{
				UE_LOG(LogWBProfile, Warning, TEXT("WB.Profile.SetLookDebug: preset %d does not exist (%d presets in BotLookPresets)."), PresetIndex, Rules->BotLookPresets.Num());
				return;
			}
			Subsystem->SetLocalPlayerLook(FCString::Atoi(*Args[0]) - 1, Rules->BotLookPresets[PresetIndex]);
		}));
}

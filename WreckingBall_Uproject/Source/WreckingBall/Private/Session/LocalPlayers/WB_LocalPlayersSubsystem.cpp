#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"

#include "Engine/Console.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/IConsoleManager.h"
#include "Hub/WB_HubGameState.h"
#include "Kismet/GameplayStatics.h"
#include "Session/WB_GameState_Base.h"
#include "Session/WB_SessionRulesData.h"
#include "Session/WB_SessionTags.h"
#include "UI/Kit/WB_LocalPlayerColumn_Base.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBLocalPlayers, Log, All);

/**
 * Sees every key of the machine before CommonUI and the game: hears the gamepads without a local player, and sends the keys of a local player
 * to the panel it controls (UWB_LocalPlayerColumn_Base). Consumes only the answer to a gamepad request and the keys a panel used.
 */
class FWB_LocalPlayersInputProcessor : public IInputProcessor
{
public:
	explicit FWB_LocalPlayersInputProcessor(UWB_LocalPlayersSubsystem* InOwner)
		: Owner(InOwner)
	{
	}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override
	{
	}

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		if (UWB_LocalPlayersSubsystem* Subsystem = Owner.Get())
		{
			const bool bHadPendingDevice = Subsystem->HasPendingDevice();
			Subsystem->HandleKeyDown(InKeyEvent.GetKey(), InKeyEvent.GetInputDeviceId(), InKeyEvent.GetPlatformUserId(), InKeyEvent.IsRepeat());
			// P1's answer to a gamepad request is consumed: it must not also reach P1's character.
			if (bHadPendingDevice && !Subsystem->HasPendingDevice())
			{
				return true;
			}
			UWB_LocalPlayerColumn_Base* Column = Subsystem->GetColumnForUser(InKeyEvent.GetPlatformUserId());
			return Column && Column->HandlePlayerKeyDown(InKeyEvent);
		}
		return false;
	}

	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		const UWB_LocalPlayersSubsystem* Subsystem = Owner.Get();
		UWB_LocalPlayerColumn_Base* Column = Subsystem ? Subsystem->GetColumnForUser(InKeyEvent.GetPlatformUserId()) : nullptr;
		return Column && Column->HandlePlayerKeyUp(InKeyEvent);
	}

	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override
	{
		const UWB_LocalPlayersSubsystem* Subsystem = Owner.Get();
		UWB_LocalPlayerColumn_Base* Column = Subsystem ? Subsystem->GetColumnForUser(InAnalogInputEvent.GetPlatformUserId()) : nullptr;
		return Column && Column->HandlePlayerAnalog(InAnalogInputEvent);
	}

	virtual const TCHAR* GetDebugName() const override
	{
		return TEXT("WB_LocalPlayers");
	}

private:
	TWeakObjectPtr<UWB_LocalPlayersSubsystem> Owner;
};

// ---- Lifecycle ----

void UWB_LocalPlayersSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UGameInstance* GameInstance = GetGameInstance();
	GameInstance->OnLocalPlayerAddedEvent.AddUObject(this, &UWB_LocalPlayersSubsystem::HandleLocalPlayerAdded);
	GameInstance->OnLocalPlayerRemovedEvent.AddUObject(this, &UWB_LocalPlayersSubsystem::HandleLocalPlayerRemoved);
	for (ULocalPlayer* LocalPlayer : GameInstance->GetLocalPlayers())
	{
		HandleLocalPlayerAdded(LocalPlayer);
	}

	if (FSlateApplication::IsInitialized())
	{
		InputProcessor = MakeShared<FWB_LocalPlayersInputProcessor>(this);
		// First of the game processors: the CommonUI cursor (index 2) turns the A button into a click, the panels must see it before.
		FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor, 0);
	}

	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UWB_LocalPlayersSubsystem::HandlePostLoadMap);
	GameInstance->GetOnPawnControllerChanged().AddDynamic(this, &UWB_LocalPlayersSubsystem::HandlePawnControllerChanged);
}

void UWB_LocalPlayersSubsystem::Deinitialize()
{
	if (InputProcessor.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
	}
	InputProcessor.Reset();

	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		GameInstance->OnLocalPlayerAddedEvent.RemoveAll(this);
		GameInstance->OnLocalPlayerRemovedEvent.RemoveAll(this);
		GameInstance->GetOnPawnControllerChanged().RemoveDynamic(this, &UWB_LocalPlayersSubsystem::HandlePawnControllerChanged);
	}

	Super::Deinitialize();
}

void UWB_LocalPlayersSubsystem::HandleLocalPlayerAdded(ULocalPlayer* LocalPlayer)
{
	if (!LocalPlayer || FindSlot(LocalPlayer) != INDEX_NONE)
	{
		return;
	}
	for (int32 Slot = 0; Slot < MaxLocalSlots; ++Slot)
	{
		if (!Slots[Slot].IsValid())
		{
			Slots[Slot] = LocalPlayer;
			UE_LOG(LogWBLocalPlayers, Log, TEXT("P%d arrives (platform user %d)."), Slot + 1, LocalPlayer->GetPlatformUserId().GetInternalId());
			OnLocalPlayersChanged.Broadcast();
			return;
		}
	}
	UE_LOG(LogWBLocalPlayers, Warning, TEXT("A local player arrived but P1-P%d are all taken: it has no P index."), MaxLocalSlots);
}

void UWB_LocalPlayersSubsystem::HandleLocalPlayerRemoved(ULocalPlayer* LocalPlayer)
{
	const int32 Slot = FindSlot(LocalPlayer);
	if (Slot == INDEX_NONE)
	{
		return;
	}
	Slots[Slot].Reset();
	InputBlocks.Remove(LocalPlayer);
	UE_LOG(LogWBLocalPlayers, Log, TEXT("P%d leaves."), Slot + 1);
	OnLocalPlayersChanged.Broadcast();
}

void UWB_LocalPlayersSubsystem::HandlePostLoadMap(UWorld* World)
{
	// Input blocks belong to a map (station, entry...): a new map starts with every local player free,
	// except the loading screen block, which covers the whole travel and is removed by the loading screen.
	for (auto It = InputBlocks.CreateIterator(); It; ++It)
	{
		const bool bLoading = It->Value.HasTagExact(WBTags::Input_Block_Loading);
		It->Value.Reset();
		if (bLoading)
		{
			It->Value.AddTag(WBTags::Input_Block_Loading);
		}
		else
		{
			It.RemoveCurrent();
		}
	}
	Columns.Reset();
	ClearPendingDevice();
	for (const TWeakObjectPtr<ULocalPlayer>& Slot : Slots)
	{
		ApplyInputBlock(Slot.Get());
	}
}

// ---- Gamepads ----

bool UWB_LocalPlayersSubsystem::IsOwnViewportActive() const
{
	// Several PIE instances share one Slate application: only the instance whose window is active listens.
	const UGameViewportClient* ViewportClient = GetGameInstance()->GetGameViewportClient();
	if (!ViewportClient || !FSlateApplication::IsInitialized())
	{
		return false;
	}
	const TSharedPtr<SWindow> ActiveWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
	return !ActiveWindow.IsValid() || ActiveWindow == ViewportClient->GetWindow();
}

void UWB_LocalPlayersSubsystem::HandleKeyDown(const FKey& Key, FInputDeviceId Device, FPlatformUserId User, bool bRepeat)
{
	if (bRepeat || !Key.IsGamepadKey() || !Device.IsValid())
	{
		return;
	}
	const bool bViewportActive = IsOwnViewportActive();
	UE_LOG(LogWBLocalPlayers, Verbose, TEXT("Gamepad %d (platform user %d) pressed %s. Viewport active: %s."),
		Device.GetId(), User.GetInternalId(), *Key.ToString(), bViewportActive ? TEXT("yes") : TEXT("no"));
	if (!bViewportActive)
	{
		return;
	}
	if (TryClaimGamepadForPlayerOne(Device, User))
	{
		return;
	}
	if (PendingDevice.IsValid() && User == IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser())
	{
		// P1 answers the request shown by the "new gamepad" pop-up: A (new player) or Y (one more gamepad for P1). B on the pop-up cancels it.
		if (Key == EKeys::Gamepad_FaceButton_Bottom)
		{
			ConfirmNewLocalPlayer(PendingDevice);
		}
		else if (Key == EKeys::Gamepad_FaceButton_Top)
		{
			AssignDeviceToPlayerOne(PendingDevice);
		}
		return;
	}
	if (!bJoinRequestsEnabled || Key != EKeys::Gamepad_FaceButton_Bottom || FindLocalPlayerForUser(User))
	{
		return;
	}
	if (PendingDevice.IsValid())
	{
		// One request at a time: another gamepad presses again once the current one is answered.
		return;
	}
	PendingDevice = Device;
	UE_LOG(LogWBLocalPlayers, Display, TEXT("Gamepad %d (no local player) pressed A. P1 answers: A = new player, Y = P1's gamepad (or WB.LocalPlayers.AnswerDevice New | P1)."), Device.GetId());
	OnUnassignedDevicePressed.Broadcast(Device);
}

bool UWB_LocalPlayersSubsystem::TryClaimGamepadForPlayerOne(FInputDeviceId Device, FPlatformUserId User)
{
	if (bPlayerOneGamepadClaimed)
	{
		return false;
	}
	bPlayerOneGamepadClaimed = true;

	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const FPlatformUserId PrimaryUser = Mapper.GetPrimaryPlatformUser();
	if (User == PrimaryUser || FindLocalPlayerForUser(User))
	{
		// Already P1's gamepad, or the gamepad of another local player: nothing moves.
		return false;
	}

	// Swap: the gamepads Windows gave to P1 go to the user of the pressing gamepad, which becomes P1's.
	TArray<FInputDeviceId> PrimaryDevices;
	Mapper.GetAllInputDevicesForUser(PrimaryUser, PrimaryDevices);
	for (const FInputDeviceId& PrimaryDevice : PrimaryDevices)
	{
		if (PrimaryDevice != Mapper.GetDefaultInputDevice())
		{
			Mapper.Internal_ChangeInputDeviceUserMapping(PrimaryDevice, User, PrimaryUser);
		}
	}
	Mapper.Internal_ChangeInputDeviceUserMapping(Device, PrimaryUser, User);
	UE_LOG(LogWBLocalPlayers, Log, TEXT("Gamepad %d pressed first: it is now P1's gamepad."), Device.GetId());
	return true;
}

bool UWB_LocalPlayersSubsystem::CanAddLocalPlayer(FString& OutReason) const
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!Rules)
	{
		OutReason = TEXT("The session rules data asset is missing (Project Settings > Game > Wrecking Ball Session).");
		return false;
	}
	const UWorld* World = GetGameInstance()->GetWorld();
	const AWB_GameState_Base* GameState = World ? World->GetGameState<AWB_GameState_Base>() : nullptr;
	if (GameState && GameState->IsJoinLocked())
	{
		OutReason = TEXT("A match is about to start.");
		return false;
	}
	const int32 MaxLocal = FMath::Min(Rules->MaxLocalPlayersPerMachine, MaxLocalSlots);
	if (GetLocalPlayerCount() >= MaxLocal)
	{
		OutReason = FString::Printf(TEXT("This machine already has %d local players."), MaxLocal);
		return false;
	}
	if (GameState && GameState->GetHumanCount() >= Rules->MaxHumansPerSession)
	{
		OutReason = TEXT("The session is full.");
		return false;
	}
	return true;
}

bool UWB_LocalPlayersSubsystem::ConfirmNewLocalPlayer(FInputDeviceId Device)
{
	if (PendingDevice == Device)
	{
		ClearPendingDevice();
	}
	if (!Device.IsValid())
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("ConfirmNewLocalPlayer: invalid gamepad."));
		return false;
	}
	FString Reason;
	if (!CanAddLocalPlayer(Reason))
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("ConfirmNewLocalPlayer refused: %s"), *Reason);
		return false;
	}

	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	FPlatformUserId User = Mapper.GetUserForInputDevice(Device);
	if (const ULocalPlayer* Owner = FindLocalPlayerForUser(User))
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("ConfirmNewLocalPlayer refused: gamepad %d already drives P%d."), Device.GetId(), GetLocalDisplayIndex(Owner));
		return false;
	}
	if (!User.IsValid())
	{
		// Unpaired gamepad: give it a platform user of its own.
		const FPlatformUserId NewUser = Mapper.AllocateNewUserId();
		Mapper.Internal_ChangeInputDeviceUserMapping(Device, NewUser, User);
		User = NewUser;
	}

	FString Error;
	ULocalPlayer* LocalPlayer = GetGameInstance()->CreateLocalPlayer(User, Error, true);
	if (!LocalPlayer)
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("ConfirmNewLocalPlayer: CreateLocalPlayer failed (%s)."), *Error);
		return false;
	}
	return true;
}

bool UWB_LocalPlayersSubsystem::AssignDeviceToPlayerOne(FInputDeviceId Device)
{
	if (PendingDevice == Device)
	{
		ClearPendingDevice();
	}
	if (!Device.IsValid())
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("AssignDeviceToPlayerOne: invalid gamepad."));
		return false;
	}
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	const FPlatformUserId PrimaryUser = Mapper.GetPrimaryPlatformUser();
	const FPlatformUserId User = Mapper.GetUserForInputDevice(Device);
	bPlayerOneGamepadClaimed = true;
	if (User == PrimaryUser)
	{
		return true;
	}
	if (const ULocalPlayer* Owner = FindLocalPlayerForUser(User))
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("AssignDeviceToPlayerOne refused: gamepad %d already drives P%d."), Device.GetId(), GetLocalDisplayIndex(Owner));
		return false;
	}
	Mapper.Internal_ChangeInputDeviceUserMapping(Device, PrimaryUser, User);
	UE_LOG(LogWBLocalPlayers, Log, TEXT("Gamepad %d is now one more gamepad of P1."), Device.GetId());
	return true;
}

ULocalPlayer* UWB_LocalPlayersSubsystem::AddLocalPlayerWithoutDevice()
{
	FString Reason;
	if (!CanAddLocalPlayer(Reason))
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("AddLocalPlayerWithoutDevice refused: %s"), *Reason);
		return nullptr;
	}
	FString Error;
	ULocalPlayer* LocalPlayer = GetGameInstance()->CreateLocalPlayer(-1, Error, true);
	if (!LocalPlayer)
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("AddLocalPlayerWithoutDevice: CreateLocalPlayer failed (%s)."), *Error);
	}
	return LocalPlayer;
}

bool UWB_LocalPlayersSubsystem::RequestLeave(ULocalPlayer* LocalPlayer)
{
	const int32 Slot = FindSlot(LocalPlayer);
	if (Slot == INDEX_NONE)
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("RequestLeave: unknown local player."));
		return false;
	}
	if (Slot == 0)
	{
		UE_LOG(LogWBLocalPlayers, Warning, TEXT("RequestLeave refused: P1 cannot leave, P1 quits the game through the pause menu."));
		return false;
	}
	UWorld* World = GetGameInstance()->GetWorld();
	APlayerController* PlayerController = LocalPlayer->GetPlayerController(World);
	if (PlayerController)
	{
		// In the hub the GameMode keeps the character for its fade (AWB_GameMode_Base::HandlePawnLeaving); elsewhere it goes at once.
		const bool bInHub = World && World->GetGameState<AWB_HubGameState>();
		UGameplayStatics::RemovePlayer(PlayerController, !bInHub);
	}
	else
	{
		GetGameInstance()->RemoveLocalPlayer(LocalPlayer);
	}
	return true;
}

// ---- P1-P4 index ----

ULocalPlayer* UWB_LocalPlayersSubsystem::FindLocalPlayerForUser(FPlatformUserId User) const
{
	return User.IsValid() ? GetGameInstance()->FindLocalPlayerFromPlatformUserId(User) : nullptr;
}

int32 UWB_LocalPlayersSubsystem::FindSlot(const ULocalPlayer* LocalPlayer) const
{
	if (!LocalPlayer)
	{
		return INDEX_NONE;
	}
	for (int32 Slot = 0; Slot < MaxLocalSlots; ++Slot)
	{
		if (Slots[Slot].Get() == LocalPlayer)
		{
			return Slot;
		}
	}
	return INDEX_NONE;
}

int32 UWB_LocalPlayersSubsystem::GetLocalDisplayIndex(const ULocalPlayer* LocalPlayer) const
{
	const int32 Slot = FindSlot(LocalPlayer);
	return Slot == INDEX_NONE ? 0 : Slot + 1;
}

ULocalPlayer* UWB_LocalPlayersSubsystem::GetLocalPlayerByDisplayIndex(int32 DisplayIndex) const
{
	return DisplayIndex >= 1 && DisplayIndex <= MaxLocalSlots ? Slots[DisplayIndex - 1].Get() : nullptr;
}

int32 UWB_LocalPlayersSubsystem::GetLocalPlayerCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ULocalPlayer>& Slot : Slots)
	{
		Count += Slot.IsValid() ? 1 : 0;
	}
	return Count;
}

void UWB_LocalPlayersSubsystem::SetJoinRequestsEnabled(bool bEnabled)
{
	bJoinRequestsEnabled = bEnabled;
	if (!bEnabled)
	{
		ClearPendingDevice();
	}
}

void UWB_LocalPlayersSubsystem::CancelPendingDevice()
{
	if (PendingDevice.IsValid())
	{
		UE_LOG(LogWBLocalPlayers, Display, TEXT("Gamepad %d request cancelled by P1."), PendingDevice.GetId());
	}
	ClearPendingDevice();
}

void UWB_LocalPlayersSubsystem::ClearPendingDevice()
{
	if (!PendingDevice.IsValid())
	{
		return;
	}
	PendingDevice = FInputDeviceId();
	OnPendingDeviceCleared.Broadcast();
}

// ---- Input blocks ----

void UWB_LocalPlayersSubsystem::PushInputBlock(ULocalPlayer* LocalPlayer, FGameplayTag Reason)
{
	if (!LocalPlayer || !Reason.IsValid())
	{
		return;
	}
	InputBlocks.FindOrAdd(LocalPlayer).AddTag(Reason);
	if (APlayerController* PlayerController = LocalPlayer->GetPlayerController(GetGameInstance()->GetWorld()))
	{
		PlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &UWB_LocalPlayersSubsystem::HandlePossessedPawnChanged);
	}
	ApplyInputBlock(LocalPlayer);
}

void UWB_LocalPlayersSubsystem::PopInputBlock(ULocalPlayer* LocalPlayer, FGameplayTag Reason)
{
	FGameplayTagContainer* Blocks = LocalPlayer ? InputBlocks.Find(LocalPlayer) : nullptr;
	if (!Blocks)
	{
		return;
	}
	Blocks->RemoveTag(Reason);
	if (Blocks->IsEmpty())
	{
		InputBlocks.Remove(LocalPlayer);
	}
	ApplyInputBlock(LocalPlayer);
}

bool UWB_LocalPlayersSubsystem::IsInputBlocked(const ULocalPlayer* LocalPlayer) const
{
	const FGameplayTagContainer* Blocks = LocalPlayer ? InputBlocks.Find(LocalPlayer) : nullptr;
	return Blocks && !Blocks->IsEmpty();
}

FGameplayTagContainer UWB_LocalPlayersSubsystem::GetInputBlocks(const ULocalPlayer* LocalPlayer) const
{
	const FGameplayTagContainer* Blocks = LocalPlayer ? InputBlocks.Find(LocalPlayer) : nullptr;
	return Blocks ? *Blocks : FGameplayTagContainer();
}

void UWB_LocalPlayersSubsystem::ApplyInputBlock(ULocalPlayer* LocalPlayer) const
{
	APlayerController* PlayerController = LocalPlayer ? LocalPlayer->GetPlayerController(GetGameInstance()->GetWorld()) : nullptr;
	if (!PlayerController)
	{
		return;
	}
	APawn* Pawn = PlayerController->GetPawn();
	if (IsInputBlocked(LocalPlayer))
	{
		PlayerController->DisableInput(PlayerController);
		if (Pawn)
		{
			Pawn->DisableInput(PlayerController);
		}
	}
	else
	{
		PlayerController->EnableInput(PlayerController);
		if (Pawn)
		{
			Pawn->EnableInput(PlayerController);
		}
	}
}

void UWB_LocalPlayersSubsystem::HandlePawnControllerChanged(APawn* Pawn, AController* Controller)
{
	const APlayerController* PlayerController = Cast<APlayerController>(Controller);
	ULocalPlayer* LocalPlayer = PlayerController && PlayerController->IsLocalController() ? PlayerController->GetLocalPlayer() : nullptr;
	if (IsInputBlocked(LocalPlayer))
	{
		ApplyInputBlock(LocalPlayer);
	}
}

void UWB_LocalPlayersSubsystem::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	APlayerController* PlayerController = NewPawn ? NewPawn->GetController<APlayerController>() : nullptr;
	if (PlayerController && IsInputBlocked(PlayerController->GetLocalPlayer()))
	{
		NewPawn->DisableInput(PlayerController);
	}
}

// ---- Panels controlled by one local player ----

void UWB_LocalPlayersSubsystem::RegisterColumn(ULocalPlayer* LocalPlayer, UWB_LocalPlayerColumn_Base* Column)
{
	if (LocalPlayer && Column)
	{
		Columns.Add(LocalPlayer, Column);
	}
}

void UWB_LocalPlayersSubsystem::UnregisterColumn(const UWB_LocalPlayerColumn_Base* Column)
{
	for (auto It = Columns.CreateIterator(); It; ++It)
	{
		if (!It.Value().IsValid() || It.Value().Get() == Column)
		{
			It.RemoveCurrent();
		}
	}
}

bool UWB_LocalPlayersSubsystem::HasColumn(const ULocalPlayer* LocalPlayer) const
{
	for (const TPair<TWeakObjectPtr<ULocalPlayer>, TWeakObjectPtr<UWB_LocalPlayerColumn_Base>>& Pair : Columns)
	{
		if (LocalPlayer && Pair.Key.Get() == LocalPlayer && Pair.Value.IsValid())
		{
			return true;
		}
	}
	return false;
}

bool UWB_LocalPlayersSubsystem::AreAllColumnsDone() const
{
	bool bAnyColumn = false;
	for (const TPair<TWeakObjectPtr<ULocalPlayer>, TWeakObjectPtr<UWB_LocalPlayerColumn_Base>>& Pair : Columns)
	{
		if (const UWB_LocalPlayerColumn_Base* Column = Pair.Value.Get())
		{
			if (!Column->IsDone())
			{
				return false;
			}
			bAnyColumn = true;
		}
	}
	return bAnyColumn;
}

UWB_LocalPlayerColumn_Base* UWB_LocalPlayersSubsystem::GetColumnForUser(FPlatformUserId User) const
{
	if (Columns.IsEmpty())
	{
		return nullptr;
	}
	ULocalPlayer* LocalPlayer = FindLocalPlayerForUser(User);
	const TWeakObjectPtr<UWB_LocalPlayerColumn_Base>* Column = LocalPlayer ? Columns.Find(LocalPlayer) : nullptr;
	if (!Column || !Column->IsValid() || IsInputBlocked(LocalPlayer) || !IsOwnViewportActive())
	{
		return nullptr;
	}
	if (PendingDevice.IsValid() && User == IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser())
	{
		return nullptr;
	}
	const UGameViewportClient* ViewportClient = GetGameInstance()->GetGameViewportClient();
	if (ViewportClient && ViewportClient->ViewportConsole && ViewportClient->ViewportConsole->ConsoleActive())
	{
		return nullptr;
	}
	return Column->Get();
}

// ---- Debug ----

void UWB_LocalPlayersSubsystem::LogState() const
{
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	UE_LOG(LogWBLocalPlayers, Display, TEXT("Local players: %d. Join requests: %s. Pending gamepad: %s."),
		GetLocalPlayerCount(), bJoinRequestsEnabled ? TEXT("on") : TEXT("off"),
		PendingDevice.IsValid() ? *FString::FromInt(PendingDevice.GetId()) : TEXT("none"));

	for (int32 Slot = 0; Slot < MaxLocalSlots; ++Slot)
	{
		const ULocalPlayer* LocalPlayer = Slots[Slot].Get();
		if (!LocalPlayer)
		{
			UE_LOG(LogWBLocalPlayers, Display, TEXT("  P%d: free"), Slot + 1);
			continue;
		}
		TArray<FInputDeviceId> Devices;
		Mapper.GetAllConnectedInputDevicesForUser(LocalPlayer->GetPlatformUserId(), Devices);
		FString DeviceList;
		for (const FInputDeviceId& Device : Devices)
		{
			DeviceList += Device == Mapper.GetDefaultInputDevice() ? TEXT(" keyboard") : FString::Printf(TEXT(" gamepad%d"), Device.GetId());
		}
		UE_LOG(LogWBLocalPlayers, Display, TEXT("  P%d: platform user %d, devices:%s, input blocks: %s"),
			Slot + 1, LocalPlayer->GetPlatformUserId().GetInternalId(), DeviceList.IsEmpty() ? TEXT(" none") : *DeviceList,
			*GetInputBlocks(LocalPlayer).ToStringSimple());
	}

	TArray<FInputDeviceId> AllDevices;
	Mapper.GetAllConnectedInputDevices(AllDevices);
	for (const FInputDeviceId& Device : AllDevices)
	{
		if (Device != Mapper.GetDefaultInputDevice() && !FindLocalPlayerForUser(Mapper.GetUserForInputDevice(Device)))
		{
			UE_LOG(LogWBLocalPlayers, Display, TEXT("  gamepad%d: no local player"), Device.GetId());
		}
	}
}

namespace WB_LocalPlayersConsole
{
	UWB_LocalPlayersSubsystem* GetSubsystem(UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		UWB_LocalPlayersSubsystem* Subsystem = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
		if (!Subsystem)
		{
			UE_LOG(LogWBLocalPlayers, Warning, TEXT("No game running: start a Play first."));
		}
		return Subsystem;
	}

	FAutoConsoleCommandWithWorld GListCommand(
		TEXT("WB.LocalPlayers.List"),
		TEXT("Lists the local players of this machine (P1-P4), their gamepads and input blocks, and the gamepads without a local player."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (const UWB_LocalPlayersSubsystem* Subsystem = GetSubsystem(World))
			{
				Subsystem->LogState();
			}
		}));

	FAutoConsoleCommandWithWorld GAddCommand(
		TEXT("WB.LocalPlayers.Add"),
		TEXT("Adds a local player without a gamepad (same refusals as a new gamepad: arrivals locked, machine or session full)."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UWB_LocalPlayersSubsystem* Subsystem = GetSubsystem(World))
			{
				Subsystem->AddLocalPlayerWithoutDevice();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GAnswerDeviceCommand(
		TEXT("WB.LocalPlayers.AnswerDevice"),
		TEXT("Answers the pending new-gamepad request. WB.LocalPlayers.AnswerDevice New (new local player) | P1 (one more gamepad for P1)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_LocalPlayersSubsystem* Subsystem = GetSubsystem(World);
			if (!Subsystem)
			{
				return;
			}
			if (!Subsystem->HasPendingDevice() || Args.IsEmpty())
			{
				UE_LOG(LogWBLocalPlayers, Display, TEXT("WB.LocalPlayers.AnswerDevice New | P1 (a gamepad without a local player must press A first)."));
				return;
			}
			const FInputDeviceId Device = Subsystem->GetPendingDevice();
			if (Args[0].Equals(TEXT("P1"), ESearchCase::IgnoreCase))
			{
				Subsystem->AssignDeviceToPlayerOne(Device);
			}
			else
			{
				Subsystem->ConfirmNewLocalPlayer(Device);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GRemoveCommand(
		TEXT("WB.LocalPlayers.Remove"),
		TEXT("Makes a local player leave. WB.LocalPlayers.Remove <2-4> (P1 cannot leave)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_LocalPlayersSubsystem* Subsystem = GetSubsystem(World);
			if (!Subsystem || Args.IsEmpty())
			{
				UE_LOG(LogWBLocalPlayers, Display, TEXT("WB.LocalPlayers.Remove <2-4>"));
				return;
			}
			Subsystem->RequestLeave(Subsystem->GetLocalPlayerByDisplayIndex(FCString::Atoi(*Args[0])));
		}));
}

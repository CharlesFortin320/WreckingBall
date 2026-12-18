#include "UI/Kit/WB_LocalPlayerColumn_Base.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/Events.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBLocalPlayerColumn, Log, All);

namespace
{
	UWB_LocalPlayersSubsystem* GetLocalPlayersSubsystem(const UWorld* World)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	}
}

UWB_LocalPlayerColumn_Base::UWB_LocalPlayerColumn_Base(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, PauseKeys({ EKeys::Gamepad_Special_Right, EKeys::P, EKeys::Pause })
	, AcceptKeys({ EKeys::Gamepad_FaceButton_Bottom, EKeys::Enter, EKeys::SpaceBar })
	, BackKeys({ EKeys::Gamepad_FaceButton_Right, EKeys::Escape, EKeys::BackSpace })
	, PreviousTabKeys({ EKeys::Gamepad_LeftShoulder, EKeys::Q })
	, NextTabKeys({ EKeys::Gamepad_RightShoulder, EKeys::E })
{
}

void UWB_LocalPlayerColumn_Base::NativeDestruct()
{
	EndPlayerControl();
	Super::NativeDestruct();
}

bool UWB_LocalPlayerColumn_Base::BeginPlayerControl(int32 PlayerIndex)
{
	EndPlayerControl();

	UWB_LocalPlayersSubsystem* LocalPlayers = GetLocalPlayersSubsystem(GetWorld());
	ULocalPlayer* LocalPlayer = LocalPlayers ? LocalPlayers->GetLocalPlayerByDisplayIndex(PlayerIndex + 1) : nullptr;
	if (!LocalPlayer)
	{
		UE_LOG(LogWBLocalPlayerColumn, Warning, TEXT("%s: no local player P%d, nobody controls this panel."), *GetName(), PlayerIndex + 1);
		return false;
	}

	ControllingPlayer = LocalPlayer;
	bIsDone = false;
	LocalPlayers->RegisterColumn(LocalPlayer, this);
	LocalPlayers->OnLocalPlayersChanged.AddUniqueDynamic(this, &UWB_LocalPlayerColumn_Base::HandleLocalPlayersChanged);
	DeviceConnectionHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddUObject(this, &UWB_LocalPlayerColumn_Base::HandleDeviceConnectionChanged);

	// The releases of the keys held now go to this panel: without a flush the game would keep them pressed.
	if (APlayerController* PlayerController = LocalPlayer->GetPlayerController(GetWorld()))
	{
		PlayerController->FlushPressedKeys();
	}
	SetCharacterHeld(bHoldsCharacter);
	OnColumnDoneChanged(false);
	return true;
}

void UWB_LocalPlayerColumn_Base::SetCharacterHeld(bool bHeld)
{
	const ULocalPlayer* LocalPlayer = ControllingPlayer.Get();
	APlayerController* PlayerController = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
	if (bHeld)
	{
		APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (Pawn)
		{
			Pawn->DisableInput(PlayerController);
			HeldCharacter = Pawn;
		}
		return;
	}
	APawn* Pawn = HeldCharacter.Get();
	HeldCharacter.Reset();
	// An input block (pause, front door) took over meanwhile: it gives the inputs back itself.
	const UWB_LocalPlayersSubsystem* LocalPlayers = GetLocalPlayersSubsystem(GetWorld());
	if (Pawn && PlayerController && !(LocalPlayers && LocalPlayers->IsInputBlocked(LocalPlayer)))
	{
		Pawn->EnableInput(PlayerController);
	}
}

void UWB_LocalPlayerColumn_Base::EndPlayerControl()
{
	SetCharacterHeld(false);
	if (DeviceConnectionHandle.IsValid())
	{
		IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(DeviceConnectionHandle);
		DeviceConnectionHandle.Reset();
	}
	if (UWB_LocalPlayersSubsystem* LocalPlayers = GetLocalPlayersSubsystem(GetWorld()))
	{
		LocalPlayers->UnregisterColumn(this);
		LocalPlayers->OnLocalPlayersChanged.RemoveDynamic(this, &UWB_LocalPlayerColumn_Base::HandleLocalPlayersChanged);
	}
	ControllingPlayer.Reset();
}

void UWB_LocalPlayerColumn_Base::SetDone(bool bNewDone)
{
	if (bIsDone == bNewDone)
	{
		return;
	}
	bIsDone = bNewDone;
	OnColumnDoneChanged(bIsDone);
	OnDoneChanged.Broadcast(this, bIsDone);
}

bool UWB_LocalPlayerColumn_Base::AreAllColumnsDone(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UWB_LocalPlayersSubsystem* LocalPlayers = GetLocalPlayersSubsystem(World);
	return LocalPlayers && LocalPlayers->AreAllColumnsDone();
}

// ---- Departures ----

void UWB_LocalPlayerColumn_Base::HandleLocalPlayersChanged()
{
	const UWB_LocalPlayersSubsystem* LocalPlayers = GetLocalPlayersSubsystem(GetWorld());
	if (LocalPlayers && LocalPlayers->GetLocalDisplayIndex(ControllingPlayer.Get()) == 0)
	{
		// Done first (the screen may close on it), then released.
		SetDone(true);
		EndPlayerControl();
	}
}

void UWB_LocalPlayerColumn_Base::HandleDeviceConnectionChanged(EInputDeviceConnectionState NewState, FPlatformUserId User, FInputDeviceId Device)
{
	const ULocalPlayer* LocalPlayer = ControllingPlayer.Get();
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	if (NewState != EInputDeviceConnectionState::Disconnected || !LocalPlayer || LocalPlayer->GetPlatformUserId() != User || Device == Mapper.GetDefaultInputDevice())
	{
		return;
	}
	TArray<FInputDeviceId> Devices;
	Mapper.GetAllConnectedInputDevicesForUser(User, Devices);
	const bool bHasOtherGamepad = Devices.ContainsByPredicate([&Mapper, Device](const FInputDeviceId& Other)
	{
		return Other != Device && Other != Mapper.GetDefaultInputDevice();
	});
	if (!bHasOtherGamepad)
	{
		UE_LOG(LogWBLocalPlayerColumn, Log, TEXT("%s: gamepad %d unplugged, its player is done."), *GetName(), Device.GetId());
		SetDone(true);
	}
}

// ---- Inputs ----

bool UWB_LocalPlayerColumn_Base::IsColumnKey(const FKeyEvent& KeyEvent) const
{
	const FKey Key = KeyEvent.GetKey();
	return Key.IsGamepadKey() || PauseKeys.Contains(Key) || AcceptKeys.Contains(Key) || BackKeys.Contains(Key) || PreviousTabKeys.Contains(Key) || NextTabKeys.Contains(Key)
		|| FSlateApplication::Get().GetNavigationDirectionFromKey(KeyEvent) != EUINavigation::Invalid;
}

bool UWB_LocalPlayerColumn_Base::HandlePlayerKeyDown(const FKeyEvent& KeyEvent)
{
	if (!IsColumnKey(KeyEvent))
	{
		// Keyboard keys without a use here (debug keys, console) go on as usual.
		return false;
	}
	const FKey Key = KeyEvent.GetKey();
	if (PauseKeys.Contains(Key))
	{
		const UWB_LocalPlayersSubsystem* LocalPlayers = GetLocalPlayersSubsystem(GetWorld());
		if (bAllowsPause && !KeyEvent.IsRepeat() && LocalPlayers && LocalPlayers->GetLocalDisplayIndex(ControllingPlayer.Get()) == 1)
		{
			OnPauseRequested.Broadcast();
		}
		return true;
	}
	if (bIsDone)
	{
		if (!KeyEvent.IsRepeat() && AcceptKeys.Contains(Key))
		{
			SetDone(false);
		}
		return true;
	}
	if (AcceptKeys.Contains(Key))
	{
		if (!KeyEvent.IsRepeat())
		{
			OnColumnAccept();
		}
	}
	else if (BackKeys.Contains(Key))
	{
		if (!KeyEvent.IsRepeat())
		{
			if (bUseCustomBack)
			{
				OnColumnBack();
			}
			else
			{
				SetDone(true);
			}
		}
	}
	else if (PreviousTabKeys.Contains(Key) || NextTabKeys.Contains(Key))
	{
		if (!KeyEvent.IsRepeat())
		{
			OnColumnTab(NextTabKeys.Contains(Key) ? 1 : -1);
		}
	}
	else
	{
		const EUINavigation Direction = FSlateApplication::Get().GetNavigationDirectionFromKey(KeyEvent);
		if (Direction != EUINavigation::Invalid)
		{
			OnColumnNavigate(Direction);
		}
	}
	return true;
}

bool UWB_LocalPlayerColumn_Base::HandlePlayerKeyUp(const FKeyEvent& KeyEvent)
{
	return IsColumnKey(KeyEvent);
}

bool UWB_LocalPlayerColumn_Base::HandlePlayerAnalog(const FAnalogInputEvent& AnalogEvent)
{
	if (!AnalogEvent.GetKey().IsGamepadKey())
	{
		return false;
	}
	// Asked even when done: the native navigation keeps its repeat state per player from it.
	const EUINavigation Direction = FSlateApplication::Get().GetNavigationDirectionFromAnalog(AnalogEvent);
	if (!bIsDone && Direction != EUINavigation::Invalid)
	{
		OnColumnNavigate(Direction);
	}
	return true;
}

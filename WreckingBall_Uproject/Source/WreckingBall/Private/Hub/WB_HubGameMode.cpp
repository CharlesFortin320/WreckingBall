#include "Hub/WB_HubGameMode.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Hub/WB_HubEntryPoint.h"
#include "Hub/WB_HubGameState.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Player/Pass/WB_PassProfile.h"
#include "Player/Look/WB_CharacterLookComponent.h"
#include "Session/WB_PlayerController.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionRulesData.h"
#include "Session/WB_SessionTags.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBHubGameMode, Log, All);

AWB_HubGameMode::AWB_HubGameMode()
{
	GameStateClass = AWB_HubGameState::StaticClass();
}

AWB_HubGameState* AWB_HubGameMode::GetHubGameState() const
{
	return GetGameState<AWB_HubGameState>();
}

AWB_HubEntryPoint* AWB_HubGameMode::GetEntryPoint() const
{
	for (TActorIterator<AWB_HubEntryPoint> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	UE_LOG(LogWBHubGameMode, Warning, TEXT("The hub map has no AWB_HubEntryPoint: arriving players appear at a PlayerStart."));
	return nullptr;
}

bool AWB_HubGameMode::IsHostPlayerOne(const AController* Player) const
{
	const APlayerController* PlayerController = Cast<APlayerController>(Player);
	const ULocalPlayer* FirstLocalPlayer = GetGameInstance() ? GetGameInstance()->GetFirstGamePlayer() : nullptr;
	if (!PlayerController || !PlayerController->IsLocalController() || !FirstLocalPlayer)
	{
		return false;
	}
	// At login (ChoosePlayerStart) the controller of P1 is not yet linked to its local player: P1 is then the one still without a controller.
	return FirstLocalPlayer->PlayerController == PlayerController || FirstLocalPlayer->PlayerController == nullptr;
}

// ---- Arrival ----

AActor* AWB_HubGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (!IsHostPlayerOne(Player) && !bRestartingTravelledPlayer)
	{
		if (AWB_HubEntryPoint* EntryPoint = GetEntryPoint())
		{
			return EntryPoint;
		}
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

void AWB_HubGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	Super::FinishRestartPlayer(NewPlayer, StartRotation);

	AWB_PlayerState* PlayerState = NewPlayer ? NewPlayer->GetPlayerState<AWB_PlayerState>() : nullptr;
	if (!PlayerState || !NewPlayer->GetPawn())
	{
		return;
	}
	ApplyHubPassProfile(NewPlayer->GetPawn());
	if (IsHostPlayerOne(NewPlayer) || bRestartingTravelledPlayer || !GetEntryPoint())
	{
		PlayerState->SetHubPresence(WBTags::Hub_Presence_Present);
		return;
	}
	StartEntry(NewPlayer);
}

void AWB_HubGameMode::HandleSeamlessTravelPlayer(AController*& C)
{
	// Back from a match (D5): the pawn is spawned inside this call (HandleStartingNewPlayer), in the house.
	TGuardValue<bool> TravelledGuard(bRestartingTravelledPlayer, true);
	Super::HandleSeamlessTravelPlayer(C);
}

void AWB_HubGameMode::ApplyHubPassProfile(APawn* Pawn) const
{
	UWB_PlayerCommandComponent* Commands = Pawn ? Pawn->FindComponentByClass<UWB_PlayerCommandComponent>() : nullptr;
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!Commands || !Rules)
	{
		return;
	}
	if (!Rules->HubPassProfile)
	{
		UE_LOG(LogWBHubGameMode, Warning, TEXT("DA_SessionRules: HubPassProfile is empty, %s keeps the match pass (teammates only)."), *Pawn->GetName());
		return;
	}
	Commands->PassProfile = Rules->HubPassProfile;
}

void AWB_HubGameMode::StartEntry(AController* Player)
{
	AWB_PlayerState* PlayerState = Player->GetPlayerState<AWB_PlayerState>();
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!Rules)
	{
		// Without the session rules the player is simply let in (the warning is already in the log).
		PlayerState->SetHubPresence(WBTags::Hub_Presence_Present);
		return;
	}

	// Blocks the inputs on the player's machine (AWB_PlayerState reacts to Entering) and faces the house.
	PlayerState->SetHubPresence(WBTags::Hub_Presence_Entering);
	const FRotator EntryRotation = GetEntryPoint()->GetEntryRotation();
	Player->GetPawn()->SetActorRotation(EntryRotation);
	Player->SetControlRotation(EntryRotation);

	if (AWB_HubGameState* HubGameState = GetHubGameState())
	{
		HubGameState->MulticastPlayerAnnounced(PlayerState);
	}

	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &AWB_HubGameMode::DoEntryDash, TWeakObjectPtr<AController>(Player)),
		FMath::Max(Rules->EntryAnnounceDelay, KINDA_SMALL_NUMBER), false);
}

void AWB_HubGameMode::DoEntryDash(TWeakObjectPtr<AController> Player)
{
	APawn* Pawn = Player.IsValid() ? Player->GetPawn() : nullptr;
	AWB_PlayerState* PlayerState = Player.IsValid() ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!Pawn || !PlayerState || !Rules)
	{
		return;
	}

	// The game's own Dash, so a character in the way is bumped as in a match.
	if (UWB_PlayerCommandComponent* Command = Pawn->FindComponentByClass<UWB_PlayerCommandComponent>())
	{
		Command->Dash();
	}
	else
	{
		UE_LOG(LogWBHubGameMode, Warning, TEXT("Entry of %s: the pawn has no UWB_PlayerCommandComponent, no Dash."), *GetNameSafe(Pawn));
	}

	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &AWB_HubGameMode::StartEntryWalk, Player),
		FMath::Max(Rules->EntryDashDuration, KINDA_SMALL_NUMBER), false);
}

void AWB_HubGameMode::StartEntryWalk(TWeakObjectPtr<AController> Player)
{
	AWB_PlayerState* PlayerState = Player.IsValid() ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	if (!PlayerState || !Rules)
	{
		return;
	}
	AWB_PlayerController* PlayerController = Cast<AWB_PlayerController>(Player.Get());
	const AWB_HubEntryPoint* EntryPoint = GetEntryPoint();
	if (!PlayerController || !EntryPoint)
	{
		// No anchor to walk to: the control is given at the Dash end.
		FinishEntry(PlayerState);
		return;
	}

	// The walk runs on the player's machine (its own movement input); it reports the arrival through NotifyEntryWalkDone.
	PlayerController->ClientWalkToEntryAnchor(EntryPoint->GetArrivalLocation());

	// Safety net on the server: the control is given back after EntryWalkMaxDuration even without the report (blocked path, lost client).
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &AWB_HubGameMode::FinishEntry, TWeakObjectPtr<AWB_PlayerState>(PlayerState)),
		FMath::Max(Rules->EntryWalkMaxDuration, KINDA_SMALL_NUMBER), false);
}

void AWB_HubGameMode::NotifyEntryWalkDone(AController* Player)
{
	FinishEntry(Player ? Player->GetPlayerState<AWB_PlayerState>() : nullptr);
}

void AWB_HubGameMode::FinishEntry(TWeakObjectPtr<AWB_PlayerState> PlayerState)
{
	if (PlayerState.IsValid() && PlayerState->GetHubPresence() == WBTags::Hub_Presence_Entering)
	{
		PlayerState->SetHubPresence(WBTags::Hub_Presence_Present);
	}
}

// ---- Departure ----

void AWB_HubGameMode::Logout(AController* Exiting)
{
	AWB_HubStation_Base::RemoveFromAllStations(this, Exiting ? Exiting->GetPlayerState<AWB_PlayerState>() : nullptr);
	Super::Logout(Exiting);
}

bool AWB_HubGameMode::HandlePawnLeaving(AController* Exiting, APawn* LeavingPawn)
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	UWB_CharacterLookComponent* Look = LeavingPawn ? LeavingPawn->FindComponentByClass<UWB_CharacterLookComponent>() : nullptr;
	if (!Rules || !Look)
	{
		UE_LOG(LogWBHubGameMode, Warning, TEXT("Departure of %s without a fade (session rules or UWB_CharacterLookComponent missing)."), *GetNameSafe(LeavingPawn));
		return false;
	}
	if (AWB_PlayerState* PlayerState = Exiting ? Exiting->GetPlayerState<AWB_PlayerState>() : nullptr)
	{
		PlayerState->SetHubPresence(WBTags::Hub_Presence_Leaving);
	}
	Look->StartFadeOut(Rules->LeaveFadeDuration);

	// No bot takes the character: it goes once the fade is over.
	TWeakObjectPtr<APawn> WeakPawn(LeavingPawn);
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [WeakPawn]()
	{
		if (WeakPawn.IsValid())
		{
			WeakPawn->Destroy();
		}
	}), FMath::Max(Rules->LeaveFadeDuration, KINDA_SMALL_NUMBER), false);
	return true;
}

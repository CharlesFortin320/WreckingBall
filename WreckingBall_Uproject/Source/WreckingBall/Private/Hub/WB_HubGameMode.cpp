#include "Hub/WB_HubGameMode.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "Hub/Launch/WB_LaunchFlowComponent.h"
#include "Hub/Recall/WB_HubRecallComponent.h"
#include "Hub/WB_HubEntryPoint.h"
#include "Hub/WB_HubGameState.h"
#include "Hub/WB_HubWelcomeCamera.h"
#include "Camera/WB_SoccerCameraManager_Base.h"
#include "Camera/WB_SoccerCamera_Base.h"
#include "HAL/IConsoleManager.h"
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

namespace
{
	/** Slot of the soccer character's Anim Blueprint that plays the welcome pose (full body, last node before the output). */
	const FName WelcomePoseSlot = TEXT("DefaultSlot");

	/** Loops of the welcome pose: far longer than any welcome screen (the pose is stopped by EndWelcome). */
	constexpr int32 WelcomePoseLoopCount = 100000;

	/** Seconds between two checks of the end of the welcome camera move (technical cadence). */
	constexpr float WelcomeCameraCheckInterval = 0.05f;

	TAutoConsoleVariable<bool> CVarSkipWelcome(
		TEXT("WB.Hub.SkipWelcome"),
		false,
		TEXT("Debug: the hub starts without its welcome screen (studio, Press Start, logo), as if bStartWithWelcome were off."));
}

AWB_HubGameMode::AWB_HubGameMode()
{
	GameStateClass = AWB_HubGameState::StaticClass();
	Recall = CreateDefaultSubobject<UWB_HubRecallComponent>(TEXT("Recall"));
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

// ---- Welcome ----

bool AWB_HubGameMode::IsInWelcome() const
{
	const AWB_HubGameState* HubGameState = GetHubGameState();
	return HubGameState && HubGameState->GetHubPhase() == WBTags::Hub_Phase_Welcome;
}

void AWB_HubGameMode::InitGameState()
{
	Super::InitGameState();
	if (!bStartWithWelcome || CVarSkipWelcome.GetValueOnGameThread())
	{
		return;
	}
	if (AWB_HubGameState* HubGameState = GetHubGameState())
	{
		HubGameState->SetHubPhase(WBTags::Hub_Phase_Welcome);
	}
	else
	{
		UE_LOG(LogWBHubGameMode, Warning, TEXT("bStartWithWelcome is on but the GameState is not an AWB_HubGameState: no welcome screen."));
	}
}

void AWB_HubGameMode::PostSeamlessTravel()
{
	// Back from a match (D5): no welcome screen, the players come straight into the house.
	if (IsInWelcome())
	{
		GetHubGameState()->SetHubPhase(WBTags::Hub_Phase_Free);
	}
	Super::PostSeamlessTravel();
}

void AWB_HubGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	const bool bHeldForWelcome = IsInWelcome() && IsHostPlayerOne(NewPlayer);
	if (bHeldForWelcome)
	{
		// The character appears at the welcome spot (ChoosePlayerStart), in its pose, inputs off, until EndWelcome.
		WelcomeHeldPlayers.AddUnique(NewPlayer);
	}
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);
	if (bHeldForWelcome)
	{
		HoldWelcomePlayer(NewPlayer);
		GetWorldTimerManager().SetTimerForNextTick(this, &AWB_HubGameMode::ApplyWelcomeView);
	}
}

void AWB_HubGameMode::ApplyWelcomeView()
{
	if (!IsInWelcome())
	{
		return;
	}
	AWB_HubWelcomeCamera* WelcomeCamera = AWB_HubWelcomeCamera::FindWelcomeCamera(this);
	if (!WelcomeCamera)
	{
		UE_LOG(LogWBHubGameMode, Warning, TEXT("The hub map has no AWB_HubWelcomeCamera: the welcome screen shows the default view."));
		return;
	}
	for (const TWeakObjectPtr<APlayerController>& Player : WelcomeHeldPlayers)
	{
		if (Player.IsValid())
		{
			Player->SetViewTarget(WelcomeCamera);
		}
	}
}

APlayerStart* AWB_HubGameMode::FindWelcomePlayerStart() const
{
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == WelcomePlayerStartTag)
		{
			return *It;
		}
	}
	UE_LOG(LogWBHubGameMode, Warning, TEXT("The hub map has no PlayerStart tagged %s: P1 lies at the usual PlayerStart during the welcome screen."),
		*WelcomePlayerStartTag.ToString());
	return nullptr;
}

void AWB_HubGameMode::HoldWelcomePlayer(APlayerController* Player) const
{
	APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}
	// Only the character's inputs: the controller keeps its own (the welcome UI and the settings screen need them).
	Pawn->DisableInput(Player);

	if (!WelcomePoseAnimation)
	{
		UE_LOG(LogWBHubGameMode, Warning, TEXT("%s: WelcomePoseAnimation is empty, P1 stands during the welcome screen."), *GetName());
		return;
	}
	PlayWelcomePose(Player, WelcomePoseAnimation, 0.f);
}

void AWB_HubGameMode::PlayWelcomePose(APlayerController* Player, UAnimSequenceBase* Animation, float BlendTime) const
{
	const ACharacter* Character = Player ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
	UAnimInstance* AnimInstance = Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (AnimInstance && Animation)
	{
		AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, WelcomePoseSlot, BlendTime, BlendTime, 1.f, WelcomePoseLoopCount);
	}
}

bool AWB_HubGameMode::IsWelcomeCameraMoving() const
{
	for (const TWeakObjectPtr<APlayerController>& Player : WelcomeHeldPlayers)
	{
		const AWB_SoccerCameraManager_Base* CameraManager = Player.IsValid() ? Cast<AWB_SoccerCameraManager_Base>(Player->PlayerCameraManager) : nullptr;
		if (CameraManager && CameraManager->IsTransitionRunning())
		{
			return true;
		}
	}
	return false;
}

void AWB_HubGameMode::MoveToHubView(APlayerController* Player, AActor* From) const
{
	AWB_SoccerCameraManager_Base* CameraManager = Cast<AWB_SoccerCameraManager_Base>(Player->PlayerCameraManager);
	if (!CameraManager || !CameraManager->StartTransitionToSharedCamera(From))
	{
		// No shared camera: the character is the view.
		Player->SetViewTarget(Player->GetPawn());
	}
}

void AWB_HubGameMode::BeginWelcomeExit()
{
	if (!IsInWelcome() || bWelcomeExitStarted)
	{
		return;
	}
	bWelcomeExitStarted = true;
	if (!WelcomeExitPoseAnimation)
	{
		UE_LOG(LogWBHubGameMode, Warning, TEXT("%s: WelcomeExitPoseAnimation is empty, P1 keeps the welcome pose after Start."), *GetName());
	}
	AWB_HubWelcomeCamera* WelcomeCamera = AWB_HubWelcomeCamera::FindWelcomeCamera(this);
	for (const TWeakObjectPtr<APlayerController>& Player : WelcomeHeldPlayers)
	{
		if (Player.IsValid())
		{
			PlayWelcomePose(Player.Get(), WelcomeExitPoseAnimation, WelcomePoseBlendTime);
			MoveToHubView(Player.Get(), WelcomeCamera);
		}
	}
	GetWorldTimerManager().SetTimer(WelcomeViewWatchTimer, this, &AWB_HubGameMode::CheckWelcomeViewArrived, WelcomeCameraCheckInterval, true);
}

void AWB_HubGameMode::CheckWelcomeViewArrived()
{
	for (const TWeakObjectPtr<APlayerController>& Player : WelcomeHeldPlayers)
	{
		const AWB_SoccerCameraManager_Base* CameraManager = Player.IsValid() ? Cast<AWB_SoccerCameraManager_Base>(Player->PlayerCameraManager) : nullptr;
		if (CameraManager && CameraManager->GetTransitionProgress() < WelcomeLogoTransitionProgress)
		{
			return;
		}
	}
	GetWorldTimerManager().ClearTimer(WelcomeViewWatchTimer);
	if (!bWelcomeViewArrived)
	{
		bWelcomeViewArrived = true;
		OnWelcomeViewArrived.Broadcast();
	}
}

void AWB_HubGameMode::EndWelcome()
{
	if (!IsInWelcome())
	{
		return;
	}
	// P1 keeps its pose until the camera has finished its move (start delay included), then gets the control.
	if (IsWelcomeCameraMoving())
	{
		GetWorldTimerManager().SetTimer(EndWelcomeRetryTimer, this, &AWB_HubGameMode::EndWelcome, WelcomeCameraCheckInterval, false);
		return;
	}
	GetWorldTimerManager().ClearTimer(EndWelcomeRetryTimer);
	GetHubGameState()->SetHubPhase(WBTags::Hub_Phase_Free);

	const bool bViewAlreadyMoved = bWelcomeExitStarted;
	bWelcomeExitStarted = false;
	TArray<TWeakObjectPtr<APlayerController>> HeldPlayers = MoveTemp(WelcomeHeldPlayers);
	for (const TWeakObjectPtr<APlayerController>& Player : HeldPlayers)
	{
		if (!Player.IsValid())
		{
			continue;
		}
		APawn* Pawn = Player->GetPawn();
		if (!Pawn)
		{
			// The character could not appear during the welcome screen (no room at the spot...): it appears now.
			RestartPlayer(Player.Get());
			MoveToHubView(Player.Get(), nullptr);
			continue;
		}
		const ACharacter* Character = Cast<ACharacter>(Pawn);
		if (UAnimInstance* AnimInstance = Character && Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInstance->StopSlotAnimation(WelcomePoseBlendTime, WelcomePoseSlot);
		}
		Pawn->EnableInput(Player.Get());
		if (!bViewAlreadyMoved)
		{
			MoveToHubView(Player.Get(), nullptr);
		}
	}
}

// ---- Arrival ----

AActor* AWB_HubGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (IsInWelcome() && IsHostPlayerOne(Player))
	{
		if (APlayerStart* WelcomeStart = FindWelcomePlayerStart())
		{
			return WelcomeStart;
		}
	}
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
	AWB_PlayerState* LeavingState = Exiting ? Exiting->GetPlayerState<AWB_PlayerState>() : nullptr;
	AWB_HubStation_Base::RemoveFromAllStations(this, LeavingState);
	if (const AWB_HubGameState* HubGameState = GetHubGameState())
	{
		HubGameState->GetLaunchFlow()->HandlePlayerLeft(LeavingState);
	}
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

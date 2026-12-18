#include "Session/WB_PlayerState.h"

#include "Ball/Type/WB_BallType.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Player/Look/WB_CharacterLookComponent.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/WB_SessionTags.h"
#include "UI/Loading/WB_LoadingScreenSubsystem.h"

AWB_PlayerState::AWB_PlayerState()
{
	bReplicates = true;
}

void AWB_PlayerState::BeginPlay()
{
	Super::BeginPlay();
	OnPawnSet.AddUniqueDynamic(this, &AWB_PlayerState::HandlePawnSet);
	ApplyLookToPawn();
	// A PlayerState that reaches this machine during a travel: its card on the loading screen takes its state.
	if (LoadState.IsValid())
	{
		if (UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this))
		{
			Loading->SetPlayerLoadState(GetPlayerId(), LoadState, GetLoadPercent());
		}
	}
}

void AWB_PlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWB_PlayerState, TeamIndex);
	DOREPLIFETIME(AWB_PlayerState, LocalDisplayIndex);
	DOREPLIFETIME(AWB_PlayerState, Look);
	DOREPLIFETIME(AWB_PlayerState, ChosenBall);
	DOREPLIFETIME(AWB_PlayerState, HubPresence);
	DOREPLIFETIME(AWB_PlayerState, HubRecallPoint);
	DOREPLIFETIME(AWB_PlayerState, LoadState);
	DOREPLIFETIME(AWB_PlayerState, LoadPercent);
}

// ---- Team ----

void AWB_PlayerState::SetTeam(int32 NewTeamIndex)
{
	NewTeamIndex = FMath::Max(NewTeamIndex, -1);
	if (NewTeamIndex == TeamIndex)
	{
		return;
	}
	TeamIndex = NewTeamIndex;
	OnRep_TeamIndex();
}

void AWB_PlayerState::OnRep_TeamIndex()
{
	OnTeamChanged.Broadcast(TeamIndex);
}

// ---- Local index ----

void AWB_PlayerState::SetLocalDisplayIndex(int32 NewIndex)
{
	LocalDisplayIndex = FMath::Max(NewIndex, 0);
}

// ---- Look ----

void AWB_PlayerState::SetLook(const FWB_PlayerLook& NewLook)
{
	if (NewLook == Look)
	{
		return;
	}
	Look = NewLook;
	OnRep_Look();
}

void AWB_PlayerState::OnRep_Look()
{
	ApplyLookToPawn();
	OnLookChanged.Broadcast(Look);
}

void AWB_PlayerState::HandlePawnSet(APlayerState* Player, APawn* NewPawn, APawn* OldPawn)
{
	ApplyLookToPawn();
}

void AWB_PlayerState::ApplyLookToPawn() const
{
	const APawn* Pawn = GetPawn();
	if (UWB_CharacterLookComponent* LookComponent = Pawn ? Pawn->FindComponentByClass<UWB_CharacterLookComponent>() : nullptr)
	{
		LookComponent->ApplyLook(Look);
	}
}

// ---- Ball ----

void AWB_PlayerState::SetChosenBall(UWB_BallType* NewBall)
{
	if (NewBall == ChosenBall)
	{
		return;
	}
	ChosenBall = NewBall;
	OnRep_ChosenBall();
}

void AWB_PlayerState::OnRep_ChosenBall()
{
	OnChosenBallChanged.Broadcast(ChosenBall);
}

// ---- Hub presence ----

void AWB_PlayerState::SetHubPresence(FGameplayTag NewPresence)
{
	if (NewPresence == HubPresence)
	{
		return;
	}
	HubPresence = NewPresence;
	OnRep_HubPresence();
}

void AWB_PlayerState::OnRep_HubPresence()
{
	// On the player's own machine: no input while entering through the front door.
	const APlayerController* PlayerController = Cast<APlayerController>(GetOwningController());
	ULocalPlayer* LocalPlayer = PlayerController && PlayerController->IsLocalController() ? PlayerController->GetLocalPlayer() : nullptr;
	UWB_LocalPlayersSubsystem* LocalPlayers = LocalPlayer ? GetGameInstance()->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	if (LocalPlayers)
	{
		if (HubPresence == WBTags::Hub_Presence_Entering)
		{
			LocalPlayers->PushInputBlock(LocalPlayer, WBTags::Input_Block_Entering);
		}
		else
		{
			LocalPlayers->PopInputBlock(LocalPlayer, WBTags::Input_Block_Entering);
		}
		if (HubPresence == WBTags::Hub_Presence_Recalled)
		{
			LocalPlayers->PushInputBlock(LocalPlayer, WBTags::Input_Block_Recall);
		}
		else
		{
			LocalPlayers->PopInputBlock(LocalPlayer, WBTags::Input_Block_Recall);
		}
	}
	ApplyRecallToPawn();
	OnHubPresenceChanged.Broadcast(HubPresence);
}

void AWB_PlayerState::ApplyRecallToPawn()
{
	if (HubPresence == WBTags::Hub_Presence_Recalled)
	{
		if (APawn* Pawn = GetPawn())
		{
			RecallHiddenPawn = Pawn;
			Pawn->SetActorHiddenInGame(true);
			Pawn->SetActorEnableCollision(false);
		}
		return;
	}
	APawn* Hidden = RecallHiddenPawn.Get();
	RecallHiddenPawn.Reset();
	// A player who leaves meanwhile does not appear again.
	if (Hidden && HubPresence == WBTags::Hub_Presence_Present)
	{
		Hidden->SetActorHiddenInGame(false);
		Hidden->SetActorEnableCollision(true);
	}
}

// ---- Travel ----

void AWB_PlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);

	// Seamless travel / reconnection: the new PlayerState keeps the choices of the player. The hub presence is not kept:
	// the hub GameMode sets it when the player comes back (D5).
	if (AWB_PlayerState* Other = Cast<AWB_PlayerState>(PlayerState))
	{
		Other->SetTeam(TeamIndex);
		Other->SetLocalDisplayIndex(LocalDisplayIndex);
		Other->SetLook(Look);
		Other->SetChosenBall(ChosenBall);
		Other->SetLoadState(LoadState, GetLoadPercent());
	}
}

// ---- Loading ----

bool AWB_PlayerState::IsLoadPending() const
{
	return LoadState == WBTags::Loading_State_Connecting || LoadState == WBTags::Loading_State_Loading;
}

void AWB_PlayerState::SetLoadState(const FGameplayTag& NewState, int32 NewPercent)
{
	const uint8 Percent = NewPercent < 0 ? UnknownLoadPercent : static_cast<uint8>(FMath::Min(NewPercent, 100));
	if (NewState == LoadState && Percent == LoadPercent)
	{
		return;
	}
	LoadState = NewState;
	LoadPercent = Percent;
	OnRep_LoadState();
}

void AWB_PlayerState::OnRep_LoadState()
{
	if (LoadState.IsValid())
	{
		if (UWB_LoadingScreenSubsystem* Loading = UWB_LoadingScreenSubsystem::GetLoadingScreenSubsystem(this))
		{
			Loading->SetPlayerLoadState(GetPlayerId(), LoadState, GetLoadPercent());
		}
	}
	OnLoadStateChanged.Broadcast(LoadState, GetLoadPercent());
}

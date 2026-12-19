#include "Hub/Station/WB_HubStation_Base.h"

#include "Hub/Recall/WB_HubRecallComponent.h"
#include "Hub/WB_HubGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/ChildConnection.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Hub/Station/WB_HubStationData.h"
#include "Net/UnrealNetwork.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionTags.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBHubStation, Log, All);

AWB_HubStation_Base::AWB_HubStation_Base()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	InteractionZone = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionZone"));
	InteractionZone->SetupAttachment(Root);
	InteractionZone->SetCollisionProfileName(UCollisionProfile::CustomCollisionProfileName);
	InteractionZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionZone->SetGenerateOverlapEvents(true);
	InteractionZone->SetLineThickness(2.f);

	CharacterAnchors = CreateDefaultSubobject<USceneComponent>(TEXT("CharacterAnchors"));
	CharacterAnchors->SetupAttachment(Root);

	CameraAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("CameraAnchor"));
	CameraAnchor->SetupAttachment(Root);
}

void AWB_HubStation_Base::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWB_HubStation_Base, Users);
}

void AWB_HubStation_Base::BeginPlay()
{
	Super::BeginPlay();
	const UGameInstance* GameInstance = GetGameInstance();
	if (UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr)
	{
		// A local player who arrives while another one uses the station is blocked too.
		LocalPlayers->OnLocalPlayersChanged.AddUniqueDynamic(this, &AWB_HubStation_Base::RefreshLocalUsers);
	}
}

void AWB_HubStation_Base::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr)
	{
		LocalPlayers->OnLocalPlayersChanged.RemoveDynamic(this, &AWB_HubStation_Base::RefreshLocalUsers);
	}
	if (bLocallyUsed && EndPlayReason == EEndPlayReason::Destroyed)
	{
		// The map goes on without the station: its menu and its view must not stay.
		EndLocalUse();
	}
	ReleaseLocalBlocks();
	Super::EndPlay(EndPlayReason);
}

// ---- Queries ----

bool AWB_HubStation_Base::IsUser(const APlayerState* PlayerState) const
{
	return PlayerState && Users.ContainsByPredicate([PlayerState](const FWB_HubStationUser& User) { return User.PlayerState == PlayerState; });
}

namespace WBHubStation
{
	/** Children of Parent in the order of their names, without the editor sprites. */
	static TArray<USceneComponent*> GetSortedChildren(const USceneComponent* Parent)
	{
		TArray<USceneComponent*> Children;
		Parent->GetChildrenComponents(false, Children);
		Children.RemoveAll([](const USceneComponent* Child) { return !Child; });
#if WITH_EDITORONLY_DATA
		// The sprites only exist in the editor: a packaged game has none to skip.
		Children.RemoveAll([](const USceneComponent* Child) { return Child->IsVisualizationComponent(); });
#endif
		Children.Sort([](const USceneComponent& A, const USceneComponent& B) { return A.GetName() < B.GetName(); });
		return Children;
	}
}

TArray<USceneComponent*> AWB_HubStation_Base::GetAnchors() const
{
	TArray<USceneComponent*> Anchors;
	if (!CharacterAnchors)
	{
		return Anchors;
	}
	for (USceneComponent* Child : WBHubStation::GetSortedChildren(CharacterAnchors))
	{
		const TArray<USceneComponent*> SetAnchors = WBHubStation::GetSortedChildren(Child);
		if (SetAnchors.IsEmpty())
		{
			Anchors.Add(Child);
		}
		else
		{
			Anchors.Append(SetAnchors);
		}
	}
	if (Anchors.IsEmpty())
	{
		Anchors.Add(CharacterAnchors);
	}
	return Anchors;
}

TArray<TArray<int32>> AWB_HubStation_Base::GetAnchorSets() const
{
	TArray<TArray<int32>> Sets;
	TMap<const USceneComponent*, int32> SetOfParent;
	const TArray<USceneComponent*> Anchors = GetAnchors();
	for (int32 Index = 0; Index < Anchors.Num(); ++Index)
	{
		const USceneComponent* Parent = Anchors[Index]->GetAttachParent();
		const int32* Known = SetOfParent.Find(Parent);
		const int32 SetIndex = Known ? *Known : SetOfParent.Add(Parent, Sets.AddDefaulted());
		Sets[SetIndex].Add(Index);
	}
	return Sets;
}

TArray<int32> AWB_HubStation_Base::FindFreeAnchors(int32 PlayerCount, float Clearance) const
{
	const TArray<USceneComponent*> Anchors = GetAnchors();
	TArray<TArray<int32>> Sets = GetAnchorSets();
	Sets.StableSort([](const TArray<int32>& A, const TArray<int32>& B) { return A.Num() < B.Num(); });

	TArray<int32> Best;
	for (const TArray<int32>& Set : Sets)
	{
		// The sets overlap in space: an anchor is taken by a user standing on it, also from another set (players of another machine).
		TArray<int32> Free = Set.FilterByPredicate([&](int32 Index)
		{
			return !Users.ContainsByPredicate([&](const FWB_HubStationUser& User)
			{
				return User.AnchorIndex == Index || (Anchors.IsValidIndex(User.AnchorIndex)
					&& FVector::Dist2D(Anchors[User.AnchorIndex]->GetComponentLocation(), Anchors[Index]->GetComponentLocation()) < Clearance);
			});
		});
		if (Free.Num() >= PlayerCount)
		{
			Free.SetNum(PlayerCount);
			return Free;
		}
		if (Free.Num() > Best.Num())
		{
			Best = MoveTemp(Free);
		}
	}
	return Best;
}

AWB_HubStation_Base* AWB_HubStation_Base::FindStationOf(const UObject* WorldContext, const APlayerState* PlayerState)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || !PlayerState)
	{
		return nullptr;
	}
	for (TActorIterator<AWB_HubStation_Base> It(World); It; ++It)
	{
		if (It->IsUser(PlayerState))
		{
			return *It;
		}
	}
	return nullptr;
}

AWB_HubStation_Base* AWB_HubStation_Base::FindStationInReach(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	TArray<AActor*> Overlapping;
	Pawn->GetOverlappingActors(Overlapping, AWB_HubStation_Base::StaticClass());
	AWB_HubStation_Base* Closest = nullptr;
	float ClosestDistance = TNumericLimits<float>::Max();
	for (AActor* Actor : Overlapping)
	{
		AWB_HubStation_Base* Station = Cast<AWB_HubStation_Base>(Actor);
		if (!Station || !Station->InteractionZone || !Station->InteractionZone->IsOverlappingActor(Pawn))
		{
			continue;
		}
		const float Distance = FVector::DistSquared(Pawn->GetActorLocation(), Station->GetActorLocation());
		if (Distance < ClosestDistance)
		{
			ClosestDistance = Distance;
			Closest = Station;
		}
	}
	return Closest;
}

UNetConnection* AWB_HubStation_Base::GetMachine(const APlayerController* PlayerController)
{
	if (!PlayerController || PlayerController->IsLocalController())
	{
		return nullptr;
	}
	UNetConnection* Connection = PlayerController->NetConnection;
	if (const UChildConnection* Child = Cast<UChildConnection>(Connection))
	{
		return Child->Parent;
	}
	return Connection;
}

// ---- Server ----

bool AWB_HubStation_Base::TryEnter(APlayerController* Requester)
{
	AWB_PlayerState* RequesterState = Requester ? Requester->GetPlayerState<AWB_PlayerState>() : nullptr;
	if (!HasAuthority() || !RequesterState)
	{
		return false;
	}
	if (!StationData)
	{
		UE_LOG(LogWBHubStation, Warning, TEXT("%s: no StationData, entry of %s refused."), *GetName(), *GetNameSafe(RequesterState));
		return false;
	}
	if (FindStationOf(this, RequesterState))
	{
		UE_LOG(LogWBHubStation, Log, TEXT("%s: %s already uses a station."), *GetName(), *GetNameSafe(RequesterState));
		return false;
	}
	if (!InteractionZone->IsOverlappingActor(Requester->GetPawn()))
	{
		UE_LOG(LogWBHubStation, Log, TEXT("%s: %s is out of reach, entry refused."), *GetName(), *GetNameSafe(RequesterState));
		return false;
	}

	// Users left the game without leaving the station: their place is free again.
	Users.RemoveAll([](const FWB_HubStationUser& User) { return User.PlayerState == nullptr; });

	const UNetConnection* Machine = GetMachine(Requester);
	if (!StationData->bPullsAllLocalPlayers)
	{
		int32 SameMachineUsers = 0;
		for (const FWB_HubStationUser& User : Users)
		{
			const APlayerController* UserController = User.PlayerState->GetPlayerController();
			SameMachineUsers += (UserController && GetMachine(UserController) == Machine) ? 1 : 0;
		}
		if (SameMachineUsers >= StationData->MaxUsersPerMachine)
		{
			UE_LOG(LogWBHubStation, Log, TEXT("%s: %d user(s) of this machine already, entry of %s refused."), *GetName(), SameMachineUsers, *GetNameSafe(RequesterState));
			return false;
		}
	}

	// Who enters: the requester first, so it is never the one left out.
	TArray<APlayerController*> Entrants = { Requester };
	if (StationData->bPullsAllLocalPlayers)
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Other = It->Get();
			const AWB_PlayerState* OtherState = Other ? Other->GetPlayerState<AWB_PlayerState>() : nullptr;
			if (OtherState && Other != Requester && GetMachine(Other) == Machine && !FindStationOf(this, OtherState))
			{
				Entrants.Add(Other);
			}
		}
	}

	const ACharacter* RequesterCharacter = Cast<ACharacter>(Requester->GetPawn());
	const UCapsuleComponent* Capsule = RequesterCharacter ? RequesterCharacter->GetCapsuleComponent() : nullptr;
	const TArray<int32> FreeAnchors = FindFreeAnchors(Entrants.Num(), Capsule ? 2.f * Capsule->GetScaledCapsuleRadius() : 0.f);
	if (FreeAnchors.IsEmpty())
	{
		UE_LOG(LogWBHubStation, Log, TEXT("%s: no free anchor, entry of %s refused."), *GetName(), *GetNameSafe(RequesterState));
		return false;
	}
	while (Entrants.Num() > FreeAnchors.Num())
	{
		UE_LOG(LogWBHubStation, Warning, TEXT("%s: no anchor left for %s."), *GetName(), *GetNameSafe(Entrants.Pop()->PlayerState.Get()));
	}

	// P1 to P4 in the order of the anchors, whoever opened the station: each character stands behind its column of the menu.
	Entrants.StableSort([](const APlayerController& A, const APlayerController& B)
	{
		return A.GetPlayerState<AWB_PlayerState>()->GetLocalDisplayIndex() < B.GetPlayerState<AWB_PlayerState>()->GetLocalDisplayIndex();
	});
	// A player on its way back to the center appears first: the station places characters that are there.
	if (const AWB_HubGameMode* HubGameMode = GetWorld()->GetAuthGameMode<AWB_HubGameMode>())
	{
		HubGameMode->GetRecall()->FinishAllRecalls();
	}
	for (int32 Index = 0; Index < Entrants.Num(); ++Index)
	{
		AddUser(Entrants[Index], FreeAnchors[Index]);
	}
	RefreshLocalUsers();
	return true;
}

bool AWB_HubStation_Base::AddUser(APlayerController* PlayerController, int32 AnchorIndex)
{
	AWB_PlayerState* PlayerState = PlayerController->GetPlayerState<AWB_PlayerState>();
	const TArray<USceneComponent*> Anchors = GetAnchors();
	if (!PlayerState || !Anchors.IsValidIndex(AnchorIndex))
	{
		return false;
	}

	if (ACharacter* Character = Cast<ACharacter>(PlayerController->GetPawn()))
	{
		// Rule of the hub pass: a held ball leaves first, toward the facing.
		if (UWB_PlayerCommandComponent* Commands = Character->FindComponentByClass<UWB_PlayerCommandComponent>(); Commands && Commands->IsHoldingBall())
		{
			Commands->CancelPassCharge();
			APawn* Receiver = nullptr;
			Commands->RequestDirectionalPass(FVector::ZeroVector, Receiver, 0.f);
		}
		const USceneComponent* Anchor = Anchors[AnchorIndex];
		const float HalfHeight = Character->GetCapsuleComponent() ? Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f;
		const FRotator Facing(0.f, Anchor->GetComponentRotation().Yaw, 0.f);
		Character->SetActorLocationAndRotation(Anchor->GetComponentLocation() + FVector(0.f, 0.f, HalfHeight), Facing, false, nullptr, ETeleportType::TeleportPhysics);
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
			Movement->DisableMovement();
		}
	}

	FWB_HubStationUser& User = Users.AddDefaulted_GetRef();
	User.PlayerState = PlayerState;
	User.AnchorIndex = AnchorIndex;
	UE_LOG(LogWBHubStation, Log, TEXT("%s: %s entered at anchor %d."), *GetName(), *GetNameSafe(PlayerState), AnchorIndex);
	OnStationEntered.Broadcast(PlayerState);
	return true;
}

bool AWB_HubStation_Base::Leave(AWB_PlayerState* PlayerState)
{
	const int32 Index = Users.IndexOfByPredicate([PlayerState](const FWB_HubStationUser& User) { return User.PlayerState == PlayerState; });
	if (!HasAuthority() || Index == INDEX_NONE)
	{
		return false;
	}
	const APlayerController* Controller = PlayerState->GetPlayerController();
	RemoveUserAt(Index);

	if (StationData && StationData->bPullsAllLocalPlayers && Controller)
	{
		// Brought in together, they leave together.
		const UNetConnection* Machine = GetMachine(Controller);
		for (int32 Other = Users.Num() - 1; Other >= 0; --Other)
		{
			const APlayerController* OtherController = Users[Other].PlayerState ? Users[Other].PlayerState->GetPlayerController() : nullptr;
			if (OtherController && GetMachine(OtherController) == Machine)
			{
				RemoveUserAt(Other);
			}
		}
	}
	RefreshLocalUsers();
	return true;
}

void AWB_HubStation_Base::RemoveUserAt(int32 Index)
{
	AWB_PlayerState* PlayerState = Users[Index].PlayerState;
	Users.RemoveAt(Index);
	const APlayerController* Controller = PlayerState ? PlayerState->GetPlayerController() : nullptr;
	if (const ACharacter* Character = Controller ? Cast<ACharacter>(Controller->GetPawn()) : nullptr)
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->SetDefaultMovementMode();
		}
	}
	UE_LOG(LogWBHubStation, Log, TEXT("%s: %s left."), *GetName(), *GetNameSafe(PlayerState));
	OnStationLeft.Broadcast(PlayerState);
}

bool AWB_HubStation_Base::HandleStationAction(AWB_PlayerState* PlayerState, FGameplayTag Action)
{
	if (!HasAuthority() || !IsUser(PlayerState))
	{
		return false;
	}
	if (StationData && StationData->bHasMenu)
	{
		UE_LOG(LogWBHubStation, Warning, TEXT("%s has a menu: action %s refused (actions are for stations without a menu)."), *GetName(), *Action.ToString());
		return false;
	}
	OnStationAction(PlayerState, Action);
	return true;
}

void AWB_HubStation_Base::RemoveFromAllStations(const UObject* WorldContext, AWB_PlayerState* PlayerState)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || !PlayerState)
	{
		return;
	}
	for (TActorIterator<AWB_HubStation_Base> It(World); It; ++It)
	{
		// Not Leave: a player who goes away does not close a shared station (bPullsAllLocalPlayers) for the others.
		AWB_HubStation_Base* Station = *It;
		const int32 Index = Station->Users.IndexOfByPredicate([PlayerState](const FWB_HubStationUser& User) { return User.PlayerState == PlayerState; });
		if (Station->HasAuthority() && Index != INDEX_NONE)
		{
			Station->RemoveUserAt(Index);
			Station->RefreshLocalUsers();
		}
	}
}

// ---- Local side ----

void AWB_HubStation_Base::OnRep_Users()
{
	RefreshLocalUsers();
}

void AWB_HubStation_Base::RefreshLocalUsers()
{
	UGameInstance* GameInstance = GetGameInstance();
	UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	if (!LocalPlayers || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	// Local players of this machine in the station now.
	TArray<AWB_PlayerState*> LocalUsers;
	for (const FWB_HubStationUser& User : Users)
	{
		const APlayerController* Controller = User.PlayerState ? User.PlayerState->GetPlayerController() : nullptr;
		if (Controller && Controller->IsLocalController())
		{
			LocalUsers.Add(User.PlayerState);
		}
	}

	for (const TWeakObjectPtr<AWB_PlayerState>& Known : KnownLocalUsers)
	{
		if (Known.IsValid() && !LocalUsers.Contains(Known.Get()))
		{
			if (APlayerController* Controller = Known->GetPlayerController())
			{
				Controller->SetIgnoreMoveInput(false);
			}
			if (!HasAuthority())
			{
				OnStationLeft.Broadcast(Known.Get());
			}
			OnLocalUserLeft(Known.Get());
		}
	}
	for (AWB_PlayerState* LocalUser : LocalUsers)
	{
		if (!KnownLocalUsers.Contains(LocalUser))
		{
			if (APlayerController* Controller = LocalUser->GetPlayerController())
			{
				Controller->SetIgnoreMoveInput(true);
			}
			if (!HasAuthority())
			{
				OnStationEntered.Broadcast(LocalUser);
			}
			OnLocalUserEntered(LocalUser);
		}
	}
	KnownLocalUsers.Reset();
	for (AWB_PlayerState* LocalUser : LocalUsers)
	{
		KnownLocalUsers.Add(LocalUser);
	}

	// Once per machine, whatever the number of players.
	if (bLocallyUsed != !LocalUsers.IsEmpty())
	{
		if (bLocallyUsed)
		{
			EndLocalUse();
		}
		else
		{
			BeginLocalUse();
		}
	}

	// The other local players of this machine wait while one of them uses the station.
	if (LocalUsers.IsEmpty())
	{
		ReleaseLocalBlocks();
		return;
	}
	for (ULocalPlayer* LocalPlayer : GameInstance->GetLocalPlayers())
	{
		const APlayerController* Controller = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
		const bool bIsUser = Controller && LocalUsers.Contains(Controller->GetPlayerState<AWB_PlayerState>());
		const bool bBlocked = BlockedLocalPlayers.Contains(LocalPlayer);
		if (!bIsUser && !bBlocked)
		{
			LocalPlayers->PushInputBlock(LocalPlayer, WBTags::Input_Block_Station);
			BlockedLocalPlayers.Add(LocalPlayer);
		}
		else if (bIsUser && bBlocked)
		{
			LocalPlayers->PopInputBlock(LocalPlayer, WBTags::Input_Block_Station);
			BlockedLocalPlayers.Remove(LocalPlayer);
		}
	}
}

void AWB_HubStation_Base::BeginLocalUse()
{
	bLocallyUsed = true;
	// Never null on the server (TryEnter refuses without it); the asset is loaded with the station on a client.
	if (!StationData)
	{
		UE_LOG(LogWBHubStation, Warning, TEXT("%s: no StationData, no camera and no menu."), *GetName());
		return;
	}

	// One screen per machine: the view of the first local player is the one shown.
	APlayerController* ViewOwner = StationData->bUsesStationCamera ? GetGameInstance()->GetFirstLocalPlayerController(GetWorld()) : nullptr;
	if (ViewOwner && !FindComponentByClass<UCameraComponent>())
	{
		UE_LOG(LogWBHubStation, Warning, TEXT("%s: bUsesStationCamera without a Camera component, the view does not change."), *GetName());
	}
	else if (ViewOwner && ViewOwner->GetViewTarget() != this)
	{
		PreviousViewTarget = ViewOwner->GetViewTarget();
		ViewOwner->SetViewTargetWithBlend(this, StationData->CameraBlendInTime, VTBlend_EaseInOut, StationData->CameraBlendExponent);
	}

	if (StationData->bHasMenu && StationData->MenuOpenDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(OpenTimer, this, &AWB_HubStation_Base::OpenLocalStation, StationData->MenuOpenDelay, false);
	}
	else
	{
		OpenLocalStation();
	}
}

void AWB_HubStation_Base::OpenLocalStation()
{
	bLocallyOpened = true;
	OnLocalStationOpened();
}

void AWB_HubStation_Base::EndLocalUse()
{
	bLocallyUsed = false;
	GetWorldTimerManager().ClearTimer(OpenTimer);
	if (bLocallyOpened)
	{
		bLocallyOpened = false;
		OnLocalStationClosed();
	}

	APlayerController* ViewOwner = GetGameInstance() ? GetGameInstance()->GetFirstLocalPlayerController(GetWorld()) : nullptr;
	// Another system took the view meanwhile: leave it.
	if (StationData && ViewOwner && ViewOwner->GetViewTarget() == this)
	{
		AActor* Back = PreviousViewTarget.IsValid() ? PreviousViewTarget.Get() : ViewOwner->GetPawn();
		ViewOwner->SetViewTargetWithBlend(Back, StationData->CameraBlendOutTime, VTBlend_EaseInOut, StationData->CameraBlendExponent);
	}
	PreviousViewTarget.Reset();
}

void AWB_HubStation_Base::ReleaseLocalBlocks()
{
	const UGameInstance* GameInstance = GetGameInstance();
	UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	for (const TWeakObjectPtr<ULocalPlayer>& Blocked : BlockedLocalPlayers)
	{
		if (LocalPlayers && Blocked.IsValid())
		{
			LocalPlayers->PopInputBlock(Blocked.Get(), WBTags::Input_Block_Station);
		}
	}
	BlockedLocalPlayers.Reset();
}

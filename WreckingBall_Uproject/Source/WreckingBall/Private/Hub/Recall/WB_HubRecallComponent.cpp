#include "Hub/Recall/WB_HubRecallComponent.h"

#include "Ball/Dribble/WB_BallDribbleComponent.h"
#include "Camera/Hub/WB_HubCameraProfile.h"
#include "Camera/WB_SoccerCameraManager_Base.h"
#include "Camera/WB_SoccerCamera_Base.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Hub/WB_HubGameMode.h"
#include "Hub/WB_HubGameState.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Player/State/WB_PlayerStateComponent.h"
#include "Player/State/WB_PlayerStateTags.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBHubRecall, Log, All);

namespace
{
	/** Gap in cm left under the capsule and between two arrival points (technical value). */
	constexpr float ArrivalClearance = 2.f;

	/** Height in cm searched around the group for the floor (technical value). */
	constexpr float FloorSearchHeight = 250.f;
}

UWB_HubRecallComponent::UWB_HubRecallComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

AWB_HubGameMode* UWB_HubRecallComponent::GetHubGameMode() const
{
	return Cast<AWB_HubGameMode>(GetOwner());
}

bool UWB_HubRecallComponent::RequestRecall(APlayerController* Player, const FVector& Center)
{
	AWB_PlayerState* PlayerState = Player ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	const ACharacter* Character = Player ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
	const AWB_HubGameState* HubState = GetHubGameMode() ? GetHubGameMode()->GetHubGameState() : nullptr;
	if (!PlayerState || !Character || !HubState || Center.ContainsNaN())
	{
		return false;
	}
	if (PlayerState->GetHubPresence() == WBTags::Hub_Presence_Recalled)
	{
		Centers.Add(PlayerState, Center);
		PlayerState->SetHubRecallPoint(FindArrivalPoint(Player, Character, Center));
		return true;
	}
	if (PlayerState->GetHubPresence() != WBTags::Hub_Presence_Present || PlayerState->GetLocalDisplayIndex() == 1
		|| HubState->GetHubPhase() != WBTags::Hub_Phase_Free || AWB_HubStation_Base::FindStationOf(this, PlayerState))
	{
		return false;
	}
	UWB_PlayerStateComponent* State = Character->FindComponentByClass<UWB_PlayerStateComponent>();
	// The Dash is moved by a Blueprint Timeline: let it end, a fraction of a second (the machine of the player asks again).
	if (State && State->IsInState(WBTags::Player_State_Dashing))
	{
		return false;
	}

	if (UWB_PlayerCommandComponent* Commands = Character->FindComponentByClass<UWB_PlayerCommandComponent>())
	{
		Commands->CancelPassCharge();
		if (State && State->IsHoldingAnything())
		{
			Commands->Drop();
		}
	}
	if (UWB_BallDribbleComponent* Dribble = Character->FindComponentByClass<UWB_BallDribbleComponent>(); Dribble && Dribble->IsDribbling())
	{
		Dribble->StopDribble();
	}
	if (State)
	{
		// Ends the dive, the feint, the stun... and keeps the hidden character from catching a ball.
		State->ChangePlayerState(WBTags::Player_State_Disabled);
	}
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
	Centers.Add(PlayerState, Center);
	PlayerState->SetHubRecallPoint(FindArrivalPoint(Player, Character, Center));
	PlayerState->SetHubPresence(WBTags::Hub_Presence_Recalled);
	UE_LOG(LogWBHubRecall, Log, TEXT("%s is sent back to the group, arrival at %s."), *GetNameSafe(PlayerState), *PlayerState->GetHubRecallPoint().ToCompactString());
	return true;
}

bool UWB_HubRecallComponent::FinishRecall(APlayerController* Player, bool bForce)
{
	AWB_PlayerState* PlayerState = Player ? Player->GetPlayerState<AWB_PlayerState>() : nullptr;
	ACharacter* Character = Player ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
	if (!PlayerState || PlayerState->GetHubPresence() != WBTags::Hub_Presence_Recalled || !Character)
	{
		return false;
	}
	if (!IsFree(Character, PlayerState->GetHubRecallPoint()))
	{
		const FVector* Center = Centers.Find(PlayerState);
		const FVector NewPoint = FindArrivalPoint(Player, Character, Center ? *Center : PlayerState->GetHubRecallPoint());
		// The same point again (last resort): no use waiting.
		const bool bMoved = !NewPoint.Equals(PlayerState->GetHubRecallPoint(), 1.f);
		PlayerState->SetHubRecallPoint(NewPoint);
		if (bMoved && !bForce)
		{
			return false;
		}
	}
	Centers.Remove(PlayerState);
	Character->SetActorLocation(PlayerState->GetHubRecallPoint(), false, nullptr, ETeleportType::TeleportPhysics);
	PlayerState->SetHubPresence(WBTags::Hub_Presence_Present);
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->SetDefaultMovementMode();
	}
	if (UWB_PlayerStateComponent* State = Character->FindComponentByClass<UWB_PlayerStateComponent>())
	{
		State->ChangePlayerState(WBTags::Player_State_Free);
	}
	return true;
}

void UWB_HubRecallComponent::FinishAllRecalls()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		FinishRecall(It->Get(), true);
	}
}

bool UWB_HubRecallComponent::IsFree(const ACharacter* Character, const FVector& Location) const
{
	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	// The points of the other players on their way are taken.
	if (const AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		for (const APlayerState* Other : GameState->PlayerArray)
		{
			const AWB_PlayerState* OtherState = Cast<AWB_PlayerState>(Other);
			if (OtherState && OtherState != Character->GetPlayerState() && OtherState->GetHubPresence() == WBTags::Hub_Presence_Recalled
				&& FVector::Dist2D(OtherState->GetHubRecallPoint(), Location) < 2.f * Radius + ArrivalClearance)
			{
				return false;
			}
		}
	}
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(WBHubRecallRoom), false, Character);
	const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
	return !GetWorld()->OverlapBlockingTestByChannel(Location, FQuat::Identity, Capsule->GetCollisionObjectType(),
		FCollisionShape::MakeCapsule(Radius, Capsule->GetScaledCapsuleHalfHeight() - ArrivalClearance * 0.5f), Params, Responses);
}

bool UWB_HubRecallComponent::IsSameRoom(const ACharacter* Character, const FVector& From, const FVector& To) const
{
	// At head height, over most of the furniture.
	const FVector Up(0.f, 0.f, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.9f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBHubRecallWall), false);
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		Params.AddIgnoredActor(*It);
	}
	FHitResult Hit;
	// A few loose objects may be in the way: they are not walls (technical limit).
	for (int32 Try = 0; Try < 8; ++Try)
	{
		if (!GetWorld()->LineTraceSingleByChannel(Hit, From + Up, To + Up, ECC_Visibility, Params))
		{
			return true;
		}
		if (!Hit.GetComponent() || !Hit.GetComponent()->IsSimulatingPhysics())
		{
			return false;
		}
		Params.AddIgnoredComponent(Hit.GetComponent());
	}
	return false;
}

FVector UWB_HubRecallComponent::FindArrivalPoint(const APlayerController* Player, const ACharacter* Character, const FVector& Center) const
{
	UWorld* World = GetWorld();
	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();

	// The group: the players of the same machine who are in the house.
	TArray<FVector> Group;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Other = It->Get();
		const AWB_PlayerState* OtherState = Other ? Other->GetPlayerState<AWB_PlayerState>() : nullptr;
		if (OtherState && Other != Player && Other->GetPawn() && OtherState->GetHubPresence() == WBTags::Hub_Presence_Present
			&& AWB_HubStation_Base::GetMachine(Other) == AWB_HubStation_Base::GetMachine(Player))
		{
			Group.Add(Other->GetPawn()->GetActorLocation());
		}
	}
	Group.Sort([&Center](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, Center) < FVector::DistSquared2D(B, Center); });

	const AWB_SoccerCamera_Base* Camera = AWB_SoccerCameraManager_Base::FindSharedCamera(this);
	const UWB_HubCameraProfile* Profile = Camera ? Camera->HubCameraProfile.Get() : nullptr;
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const ANavigationData* NavData = Navigation ? Navigation->GetNavDataForProps(Character->GetNavAgentPropertiesRef(), Character->GetActorLocation()) : nullptr;
	if (!Profile || !NavData)
	{
		UE_LOG(LogWBHubRecall, Warning, TEXT("No arrival point searched: %s is missing."), Profile ? TEXT("the NavMesh of the house") : TEXT("the HubCameraProfile of the shared camera"));
	}
	else
	{
		const float Step = 2.f * Radius + ArrivalClearance;
		const FVector Extent(Step * 0.5f, Step * 0.5f, FloorSearchHeight);
		const FVector Feet(0.f, 0.f, HalfHeight);
		// Twice the radius when nothing fits within it.
		const int32 Rings = FMath::CeilToInt(2.f * Profile->RecallSearchRadius / Step);
		for (int32 Ring = 0; Ring <= Rings; ++Ring)
		{
			const int32 Count = Ring == 0 ? 1 : 6 * Ring;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Angle = UE_TWO_PI * Index / Count;
				const FVector Candidate = Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * (Ring * Step);
				FNavLocation OnNav;
				if (!Navigation->ProjectPointToNavigation(Candidate - Feet, OnNav, Extent, NavData))
				{
					continue;
				}
				// The NavMesh floats a little over the floor.
				FHitResult Floor;
				const FCollisionQueryParams FloorParams(SCENE_QUERY_STAT(WBHubRecallFloor), false, Character);
				const bool bFloor = World->LineTraceSingleByChannel(Floor, OnNav.Location + Feet, OnNav.Location - Feet, Capsule->GetCollisionObjectType(), FloorParams);
				const FVector Location(OnNav.Location.X, OnNav.Location.Y, (bFloor ? Floor.ImpactPoint.Z : OnNav.Location.Z) + HalfHeight + ArrivalClearance);
				if (!IsFree(Character, Location))
				{
					continue;
				}
				for (const FVector& Mate : Group)
				{
					FNavLocation MateOnNav;
					if (!IsSameRoom(Character, Location, Mate) || !Navigation->ProjectPointToNavigation(Mate - Feet, MateOnNav, Extent, NavData))
					{
						continue;
					}
					FPathFindingQuery Query(this, *NavData, OnNav.Location, MateOnNav.Location);
					Query.SetAllowPartialPaths(false);
					if (Navigation->TestPathSync(Query))
					{
						return Location;
					}
				}
			}
		}
	}

	// Last resort: the PlayerStart of the house.
	const AWB_HubGameMode* GameMode = GetHubGameMode();
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		if (GameMode && It->PlayerStartTag != GameMode->WelcomePlayerStartTag)
		{
			UE_LOG(LogWBHubRecall, Warning, TEXT("No free arrival point near %s for %s: it comes back at %s."), *Center.ToCompactString(), *GetNameSafe(Character), *It->GetName());
			return It->GetActorLocation();
		}
	}
	UE_LOG(LogWBHubRecall, Warning, TEXT("No free arrival point and no PlayerStart in the house for %s: it comes back at the center of the group."), *GetNameSafe(Character));
	return Center;
}

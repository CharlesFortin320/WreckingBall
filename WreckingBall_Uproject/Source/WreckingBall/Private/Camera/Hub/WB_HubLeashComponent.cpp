#include "Camera/Hub/WB_HubLeashComponent.h"

#include "Camera/Hub/WB_HubCameraFramingComponent.h"
#include "Camera/Hub/WB_HubCameraProfile.h"
#include "Camera/WB_SoccerCameraManager_Base.h"
#include "Camera/WB_SoccerCamera_Base.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/State/WB_PlayerStateComponent.h"
#include "Player/State/WB_PlayerStateTags.h"
#include "UI/GroundRing/WB_GroundRingComponent.h"

namespace
{
	/** Share of the input kept against the edge: the player still turns toward the stick, its speed is not visible (technical value). */
	constexpr double BlockedInputScale = 0.001;
}

UWB_HubLeashComponent::UWB_HubLeashComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After every move of the frame (walk, Dash, dive, feint).
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

UWB_HubLeashComponent* UWB_HubLeashComponent::Find(const APawn* Pawn)
{
	const AWB_SoccerCamera_Base* Camera = AWB_SoccerCameraManager_Base::FindSharedCamera(Pawn);
	return Camera ? Camera->HubLeash.Get() : nullptr;
}

bool UWB_HubLeashComponent::IsLeashed(const APawn* Pawn) const
{
	if (!Pawn || !Framing || !Framing->IsRunning())
	{
		return false;
	}
	TArray<APawn*> LocalPawns;
	Framing->GatherLocalPawns(LocalPawns);
	// P1 is the first one.
	return LocalPawns.Find(const_cast<APawn*>(Pawn)) > 0;
}

float UWB_HubLeashComponent::LimitDistance(const APawn* Pawn, FVector Direction, float Distance)
{
	const UWB_HubLeashComponent* Leash = Pawn ? Find(Pawn) : nullptr;
	FVector2D Min;
	FVector2D Max;
	if (!Leash || !Leash->IsLeashed(Pawn) || !Leash->Framing->GetLeashRange(Pawn, Min, Max))
	{
		return Distance;
	}
	const FVector2D Position = Leash->Framing->ToScreenAxes(Pawn->GetActorLocation());
	const FVector2D Way = Leash->Framing->ToScreenAxes(Direction.GetSafeNormal2D());
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		if (FMath::Abs(Way[Axis]) > KINDA_SMALL_NUMBER)
		{
			const double Room = Way[Axis] > 0.0 ? Max[Axis] - Position[Axis] : Position[Axis] - Min[Axis];
			Distance = FMath::Min(Distance, static_cast<float>(FMath::Max(Room, 0.0) / FMath::Abs(Way[Axis])));
		}
	}
	return Distance;
}

void UWB_HubLeashComponent::FilterMoveInput(APawn* Pawn)
{
	const FVector Input = Pawn ? Pawn->GetPendingMovementInputVector() : FVector::ZeroVector;
	UWB_HubLeashComponent* Leash = Input.IsNearlyZero() ? nullptr : Find(Pawn);
	FVector2D Min;
	FVector2D Max;
	if (!Leash || !Leash->IsLeashed(Pawn) || !Leash->Framing->GetLeashRange(Pawn, Min, Max))
	{
		return;
	}
	const UWB_HubCameraProfile* Profile = Leash->Framing->GetProfile();
	const FVector2D Position = Leash->Framing->ToScreenAxes(Pawn->GetActorLocation());
	const FVector2D Wanted = Leash->Framing->ToScreenAxes(Input);
	FVector2D Allowed = Wanted;
	bool bPushing = false;
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		if (FMath::IsNearlyZero(Wanted[Axis]))
		{
			continue;
		}
		const double Room = Wanted[Axis] > 0.0 ? Max[Axis] - Position[Axis] : Position[Axis] - Min[Axis];
		if (Room < Profile->LeashSlowdownDistance)
		{
			Allowed[Axis] *= FMath::Clamp(Room / FMath::Max<double>(Profile->LeashSlowdownDistance, 1.0), BlockedInputScale, 1.0);
		}
		// A stick leaning slightly toward the edge while walking along it is not a push (half of the input, technical value).
		bPushing |= Room < Profile->LeashSignalDistance && FMath::Abs(Wanted[Axis]) > 0.5 * Wanted.Size();
	}
	if (bPushing)
	{
		Leash->PushingPawns.AddUnique(Pawn);
	}
	if (!Allowed.Equals(Wanted))
	{
		Pawn->ConsumeMovementInputVector();
		// Forced: this input was already accepted.
		Pawn->AddMovementInput(Leash->Framing->ToWorld(Allowed, Input.Z), 1.f, true);
	}
}

void UWB_HubLeashComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TArray<APawn*> LocalPawns;
	if (Framing && Framing->IsRunning())
	{
		Framing->GatherLocalPawns(LocalPawns);
	}
	// P1 is never held.
	if (!LocalPawns.IsEmpty())
	{
		LocalPawns.RemoveAt(0);
	}
	for (auto It = LastLocations.CreateIterator(); It; ++It)
	{
		APawn* Known = It.Key().Get();
		if (!Known || !LocalPawns.Contains(Known))
		{
			SetEdgePulse(Known, false);
			It.RemoveCurrent();
		}
	}
	for (APawn* Pawn : LocalPawns)
	{
		HoldPawn(Pawn);
		SetEdgePulse(Pawn, PushingPawns.Contains(Pawn));
		LastLocations.Add(Pawn, Pawn->GetActorLocation());
	}
	PushingPawns.Reset();
}

void UWB_HubLeashComponent::HoldPawn(APawn* Pawn)
{
	const FVector* Last = LastLocations.Find(Pawn);
	const ACharacter* Character = Cast<ACharacter>(Pawn);
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	// No movement mode: the character was placed at a station.
	if (!Last || !Movement || Movement->MovementMode == MOVE_None)
	{
		return;
	}
	const UWB_PlayerStateComponent* State = Pawn->FindComponentByClass<UWB_PlayerStateComponent>();
	if (State && (State->IsInState(WBTags::Player_State_Stunned) || State->IsInState(WBTags::Player_State_Down)))
	{
		return;
	}
	FVector2D Min;
	FVector2D Max;
	if (!Framing->GetLeashRange(Pawn, Min, Max))
	{
		return;
	}
	const FVector Location = Pawn->GetActorLocation();
	const FVector2D Before = Framing->ToScreenAxes(*Last);
	const FVector2D Now = Framing->ToScreenAxes(Location);
	FVector2D Held = Now;
	FVector2D Velocity = Framing->ToScreenAxes(Movement->Velocity);
	bool bHeld = false;
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		// The edge may have moved over the player (P1 walked away): it holds where it was, it is never pulled.
		Held[Axis] = FMath::Clamp(Now[Axis], FMath::Min(Min[Axis], Before[Axis]), FMath::Max(Max[Axis], Before[Axis]));
		if (!FMath::IsNearlyEqual(Held[Axis], Now[Axis], 0.01))
		{
			bHeld = true;
			if (Velocity[Axis] * (Now[Axis] - Held[Axis]) > 0.0)
			{
				Velocity[Axis] = 0.0;
			}
		}
	}
	if (bHeld)
	{
		Pawn->SetActorLocation(Framing->ToWorld(Held, Location.Z), true);
		Movement->Velocity = Framing->ToWorld(Velocity, Movement->Velocity.Z);
	}
}

void UWB_HubLeashComponent::SetEdgePulse(APawn* Pawn, bool bActive) const
{
	if (UWB_GroundRingComponent* Ring = Pawn ? Pawn->FindComponentByClass<UWB_GroundRingComponent>() : nullptr)
	{
		Ring->SetEdgePulse(bActive);
	}
}

#include "Camera/Hub/WB_HubCameraFramingComponent.h"

#include "Camera/Hub/WB_HubCameraProfile.h"
#include "Debug/WB_DebugTextSubsystem.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Session/LocalPlayers/WB_LocalPlayersSubsystem.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionTags.h"

namespace
{
#if ENABLE_DRAW_DEBUG
	TAutoConsoleVariable<bool> CVarHubCameraDebug(
		TEXT("WB.HubCamera.Debug"),
		false,
		TEXT("Debug: draws the hub camera framing: box of the framed players (green), safe zone now (yellow) and at the maximum distance (red), focus, distance, players left out."),
		ECVF_Cheat);
#endif

	/** Geometry of the view on flat ground, in the axes of the screen (X = up of the screen, Y = right). */
	struct FGroundView
	{
		/** Yaw of the camera. */
		FRotator Yaw = FRotator::ZeroRotator;
		/** Tangent of the half width of the safe zone. */
		float TanSafeH = 1.f;
		/** A ground point X in front of the focus is at height X * Up in the image and X * Along farther than the focus; UpRatio = Up / tangent of the half height. */
		float UpRatio = 1.f;
		float Along = 0.f;

		FGroundView(const UWB_HubCameraProfile& Profile, float Aspect)
		{
			Yaw = FRotator(0.f, Profile.Yaw, 0.f);
			const float Safe = 1.f - 2.f * FMath::Clamp(Profile.SafeZoneMargin, 0.f, 0.4f);
			const float TanHalfH = FMath::Tan(FMath::DegreesToRadians(Profile.FieldOfView * 0.5f));
			TanSafeH = FMath::Max(TanHalfH * Safe, KINDA_SMALL_NUMBER);
			const float TanSafeV = FMath::Max(TanSafeH / FMath::Max(Aspect, KINDA_SMALL_NUMBER), KINDA_SMALL_NUMBER);
			const float Down = FMath::DegreesToRadians(-Profile.Pitch);
			UpRatio = FMath::Sin(Down) / TanSafeV;
			// Kept under UpRatio (division guard): the horizon would be in the image.
			Along = FMath::Min(FMath::Cos(Down), UpRatio * 0.95f);
		}

		FVector2D ToScreenAxes(const FVector& World) const
		{
			const FVector Local = Yaw.UnrotateVector(World);
			return FVector2D(Local.X, Local.Y);
		}

		FVector ToWorld(const FVector2D& Ground, float Z) const
		{
			const FVector World = Yaw.RotateVector(FVector(Ground.X, Ground.Y, 0.f));
			return FVector(World.X, World.Y, Z);
		}

		/** Smallest distance that holds Box in the safe zone, and the focus that goes with it. The near side takes more room in the image than the far side: the focus is not the middle of the box. */
		float Frame(const FBox2D& Box, FVector2D& OutFocus) const
		{
			const FVector2D Size = Box.GetSize();
			const float NearGap = Size.X * (UpRatio - Along) / (2.f * UpRatio);
			OutFocus = FVector2D(Box.Min.X + NearGap, Box.GetCenter().Y);
			const float ForHeight = NearGap * (UpRatio + Along);
			const float ForWidth = 0.5f * Size.Y / TanSafeH + NearGap * Along;
			return FMath::Max(ForHeight, ForWidth);
		}

		/** Largest depth (X) of a box of width SizeY that Frame holds at Distance. */
		double GetMaxDepth(double Distance, double SizeY) const
		{
			double NearGap = Distance / (UpRatio + Along);
			if (Along > KINDA_SMALL_NUMBER)
			{
				NearGap = FMath::Min(NearGap, (Distance - 0.5 * SizeY / TanSafeH) / Along);
			}
			return FMath::Max(NearGap, 0.0) * 2.0 * UpRatio / (UpRatio - Along);
		}

		/** Largest width (Y) of a box of depth SizeX that Frame holds at Distance. */
		double GetMaxWidth(double Distance, double SizeX) const
		{
			const double NearGap = SizeX * (UpRatio - Along) / (2.0 * UpRatio);
			return FMath::Max(Distance - NearGap * Along, 0.0) * 2.0 * TanSafeH;
		}

		/** Corners on the ground of the safe zone seen at Distance from Focus. */
		void GetSafeZone(const FVector2D& Focus, float Distance, FVector2D (&OutCorners)[4]) const
		{
			const float Far = Distance / (UpRatio - Along);
			const float Near = -Distance / (UpRatio + Along);
			const float FarHalf = (Distance + Far * Along) * TanSafeH;
			const float NearHalf = (Distance + Near * Along) * TanSafeH;
			OutCorners[0] = Focus + FVector2D(Near, -NearHalf);
			OutCorners[1] = Focus + FVector2D(Near, NearHalf);
			OutCorners[2] = Focus + FVector2D(Far, FarHalf);
			OutCorners[3] = Focus + FVector2D(Far, -FarHalf);
		}
	};

	FBox2D PaddedBox(const FGroundView& View, const APawn& Pawn, float Padding)
	{
		const FVector2D Center = View.ToScreenAxes(Pawn.GetActorLocation());
		return FBox2D(Center - FVector2D(Padding), Center + FVector2D(Padding));
	}
}

UWB_HubCameraFramingComponent::UWB_HubCameraFramingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UWB_HubCameraFramingComponent::IsPawnFramed(const APawn* Pawn) const
{
	return Pawn && FramedPawns.Contains(Pawn);
}

void UWB_HubCameraFramingComponent::GatherLocalPawns(TArray<APawn*>& OutPawns) const
{
	OutPawns.Reset();
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	if (!GameInstance)
	{
		return;
	}
	const ULocalPlayer* PlayerOne = GameInstance->GetFirstGamePlayer();
	for (const ULocalPlayer* LocalPlayer : GameInstance->GetLocalPlayers())
	{
		const APlayerController* Controller = LocalPlayer ? LocalPlayer->GetPlayerController(World) : nullptr;
		APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		if (LocalPlayer == PlayerOne)
		{
			if (!Pawn)
			{
				OutPawns.Reset();
				return;
			}
			OutPawns.Insert(Pawn, 0);
			continue;
		}
		const AWB_PlayerState* PlayerState = Controller ? Controller->GetPlayerState<AWB_PlayerState>() : nullptr;
		if (Pawn && PlayerState && PlayerState->GetHubPresence() == WBTags::Hub_Presence_Present)
		{
			OutPawns.Add(Pawn);
		}
	}
}

bool UWB_HubCameraFramingComponent::IsPaused() const
{
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const UWB_LocalPlayersSubsystem* LocalPlayers = GameInstance ? GameInstance->GetSubsystem<UWB_LocalPlayersSubsystem>() : nullptr;
	return LocalPlayers && LocalPlayers->GetInputBlocks(GameInstance->GetFirstGamePlayer()).HasTagExact(WBTags::Input_Block_Pause);
}

bool UWB_HubCameraFramingComponent::IsRunning() const
{
	// The camera ticks every frame: past a few frames (even slow ones) it is in another mode (technical value).
	return bStarted && LastProfile.IsValid() && GetWorld() && GetWorld()->GetTimeSeconds() - LastUpdateTime < 0.5;
}

FVector2D UWB_HubCameraFramingComponent::ToScreenAxes(const FVector& World) const
{
	const FVector Local = FRotator(0.f, LastProfile.IsValid() ? LastProfile->Yaw : 0.f, 0.f).UnrotateVector(World);
	return FVector2D(Local.X, Local.Y);
}

FVector UWB_HubCameraFramingComponent::ToWorld(const FVector2D& Ground, double Z) const
{
	const FVector World = FRotator(0.f, LastProfile.IsValid() ? LastProfile->Yaw : 0.f, 0.f).RotateVector(FVector(Ground.X, Ground.Y, 0.0));
	return FVector(World.X, World.Y, Z);
}

FVector UWB_HubCameraFramingComponent::GetGroupCenter() const
{
	FBox Box(ForceInit);
	for (const TWeakObjectPtr<APawn>& Pawn : FramedPawns)
	{
		if (Pawn.IsValid())
		{
			Box += Pawn->GetActorLocation();
		}
	}
	return Box.IsValid ? Box.GetCenter() : Focus;
}

bool UWB_HubCameraFramingComponent::FitsWithGroup(const FVector& Location) const
{
	const UWB_HubCameraProfile* Profile = LastProfile.Get();
	if (!Profile)
	{
		return false;
	}
	const FGroundView View(*Profile, LastAspect);
	const FVector2D Center = View.ToScreenAxes(Location);
	FBox2D Box(Center - FVector2D(Profile->CharacterPadding), Center + FVector2D(Profile->CharacterPadding));
	for (const TWeakObjectPtr<APawn>& Pawn : FramedPawns)
	{
		if (Pawn.IsValid())
		{
			Box += PaddedBox(View, *Pawn, Profile->CharacterPadding);
		}
	}
	FVector2D Unused;
	return View.Frame(Box, Unused) <= Profile->MaxDistance;
}

bool UWB_HubCameraFramingComponent::GetLeashRange(const APawn* Pawn, FVector2D& OutMin, FVector2D& OutMax) const
{
	const UWB_HubCameraProfile* Profile = LastProfile.Get();
	if (!Profile || !Pawn)
	{
		return false;
	}
	const FGroundView View(*Profile, LastAspect);
	const double Padding = Profile->CharacterPadding;
	FBox2D Others(ForceInit);
	for (const TWeakObjectPtr<APawn>& Framed : FramedPawns)
	{
		if (Framed.IsValid() && Framed.Get() != Pawn)
		{
			Others += PaddedBox(View, *Framed, Padding);
		}
	}
	if (!Others.bIsValid)
	{
		return false;
	}
	const double Limit = Profile->MaxDistance * (1.0 - Profile->RejoinMargin);
	const FVector2D OthersSize = Others.GetSize();
	const FVector2D Size = (Others + PaddedBox(View, *Pawn, Padding)).GetSize();
	// The depth the group takes lowers the width left, and the other way around. A player far out on one axis still gets a range on the other.
	const double Depth = FMath::Min(Size.X, FMath::Max(View.GetMaxDepth(Limit, OthersSize.Y), OthersSize.X));
	const double Width = FMath::Min(Size.Y, FMath::Max(View.GetMaxWidth(Limit, OthersSize.X), OthersSize.Y));
	const FVector2D Room(FMath::Max(View.GetMaxDepth(Limit, Width), OthersSize.X), FMath::Max(View.GetMaxWidth(Limit, Depth), OthersSize.Y));
	OutMin = Others.Max - Room + FVector2D(Padding);
	OutMax = Others.Min + Room - FVector2D(Padding);
	return true;
}

void UWB_HubCameraFramingComponent::SelectFramedPawns(const UWB_HubCameraProfile& Profile, float Aspect, const TArray<APawn*>& Pawns, TArray<APawn*>& OutFramed) const
{
	const FGroundView View(Profile, Aspect);
	APawn* PlayerOne = Pawns[0];
	OutFramed.Reset();
	OutFramed.Add(PlayerOne);
	FBox2D Box = PaddedBox(View, *PlayerOne, Profile.CharacterPadding);

	TArray<APawn*> Others(Pawns);
	Others.RemoveAt(0);
	Others.Sort([this, PlayerOne](const APawn& A, const APawn& B)
	{
		const bool bAFramed = IsPawnFramed(&A);
		const bool bBFramed = IsPawnFramed(&B);
		return bAFramed != bBFramed ? bAFramed : A.GetSquaredDistanceTo(PlayerOne) < B.GetSquaredDistanceTo(PlayerOne);
	});
	for (APawn* Other : Others)
	{
		const FBox2D Extended = Box + PaddedBox(View, *Other, Profile.CharacterPadding);
		// At the first update nobody is framed yet: no margin.
		const float Limit = Profile.MaxDistance * (bStarted && !IsPawnFramed(Other) ? 1.f - Profile.RejoinMargin : 1.f);
		FVector2D Unused;
		if (View.Frame(Extended, Unused) <= Limit)
		{
			Box = Extended;
			OutFramed.Add(Other);
		}
	}
}

bool UWB_HubCameraFramingComponent::UpdateFraming(const UWB_HubCameraProfile& Profile, float Aspect, float DeltaSeconds, FVector& OutFocus, float& OutDistance)
{
	TArray<APawn*> LocalPawns;
	GatherLocalPawns(LocalPawns);
	LastProfile = &Profile;
	LastAspect = Aspect;
	if (!LocalPawns.IsEmpty())
	{
		LastUpdateTime = GetWorld()->GetTimeSeconds();
	}
	if (LocalPawns.IsEmpty() || (bStarted && IsPaused()))
	{
		OutFocus = Focus;
		OutDistance = Distance;
		return bStarted;
	}

	TArray<APawn*> Framed;
	SelectFramedPawns(Profile, Aspect, LocalPawns, Framed);
	bool bGroupChanged = Framed.Num() != FramedPawns.Num();
	for (const APawn* Pawn : Framed)
	{
		bGroupChanged |= !IsPawnFramed(Pawn);
	}
	if (bGroupChanged)
	{
		FramedPawns.Reset();
		FramedPawns.Append(Framed);
		TimeSinceGroupChange = 0.f;
	}
	else
	{
		TimeSinceGroupChange += DeltaSeconds;
	}

	// Box of the framed players. A falling character does not move the camera up or down.
	const FGroundView View(Profile, Aspect);
	FBox2D Box(ForceInit);
	float HeightSum = 0.f;
	int32 HeightCount = 0;
	for (const APawn* Pawn : Framed)
	{
		Box += PaddedBox(View, *Pawn, Profile.CharacterPadding);
		const ACharacter* Character = Cast<ACharacter>(Pawn);
		if (!bStarted || !Character || !Character->GetCharacterMovement()->IsFalling())
		{
			HeightSum += Pawn->GetActorLocation().Z;
			++HeightCount;
		}
	}
	const float Height = HeightCount > 0 ? HeightSum / HeightCount : HeldTarget.Z;

	FVector2D GroundFocus;
	const float WantedDistance = FMath::Clamp(View.Frame(Box, GroundFocus), Profile.MinDistance, FMath::Max(Profile.MinDistance, Profile.MaxDistance));
	FVector Target = View.ToWorld(GroundFocus, Height);

	// P1 alone: the camera looks ahead of its walk.
	const FVector Velocity = Framed[0]->GetVelocity();
	if (Velocity.SizeSquared2D() >= FMath::Square(FMath::Max(Profile.LookAheadMinSpeed, 1.f)))
	{
		WalkDirection = Velocity.GetSafeNormal2D();
	}
	const FVector WantedLookAhead = Framed.Num() == 1 ? WalkDirection * Profile.SoloLookAhead : FVector::ZeroVector;

	if (!bStarted)
	{
		bStarted = true;
		LookAhead = FVector::ZeroVector;
		WalkDirection = FVector::ZeroVector;
		// No soft start: the camera is already on its target.
		TimeSinceGroupChange = Profile.GroupChangeBlendTime;
		HeldTarget = Target;
		Focus = Target;
		Distance = WantedDistance;
	}
	else
	{
		LookAhead = FMath::VInterpTo(LookAhead, WantedLookAhead, DeltaSeconds, Profile.LookAheadSpeed);
		Target += LookAhead;

		// Dead zone: the held target is pulled by the real one, only past the zone.
		const FVector Gap = FVector(Target.X - HeldTarget.X, Target.Y - HeldTarget.Y, 0.f);
		const float GapSize = Gap.Size();
		if (GapSize > Profile.DeadZone)
		{
			HeldTarget += Gap * ((GapSize - Profile.DeadZone) / GapSize);
		}
		HeldTarget.Z = Target.Z;

		// Soft start after a change of the group.
		const float Ease = Profile.GroupChangeBlendTime > 0.f ? FMath::Clamp(TimeSinceGroupChange / Profile.GroupChangeBlendTime, 0.f, 1.f) : 1.f;
		const auto Follow = [DeltaSeconds, Ease](float Speed)
		{
			return Speed > 0.f ? 1.f - FMath::Exp(-Speed * Ease * DeltaSeconds) : 1.f;
		};
		Focus = FMath::Lerp(Focus, HeldTarget, Follow(Profile.PositionLagSpeed));
		Distance = FMath::Lerp(Distance, WantedDistance, Follow(WantedDistance > Distance ? Profile.ZoomOutSpeed : Profile.ZoomInSpeed));
	}

	OutFocus = Focus;
	OutDistance = Distance;
#if ENABLE_DRAW_DEBUG
	if (CVarHubCameraDebug.GetValueOnGameThread())
	{
		DrawDebug(Profile, Aspect, LocalPawns, WantedDistance);
	}
#endif
	return true;
}

void UWB_HubCameraFramingComponent::DrawDebug(const UWB_HubCameraProfile& Profile, float Aspect, const TArray<APawn*>& LocalPawns, float WantedDistance) const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	const FGroundView View(Profile, Aspect);
	const auto DrawLoop = [World, &View, this](const FVector2D (&Corners)[4], const FColor& Color)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			DrawDebugLine(World, View.ToWorld(Corners[i], Focus.Z), View.ToWorld(Corners[(i + 1) % 4], Focus.Z), Color, false, -1.f, SDPG_Foreground, 8.f);
		}
	};

	FBox2D Box(ForceInit);
	int32 LeftOut = 0;
	for (const APawn* Pawn : LocalPawns)
	{
		if (IsPawnFramed(Pawn))
		{
			Box += PaddedBox(View, *Pawn, Profile.CharacterPadding);
		}
		else
		{
			++LeftOut;
		}
	}
	const FVector2D BoxCorners[4] = { Box.Min, FVector2D(Box.Min.X, Box.Max.Y), Box.Max, FVector2D(Box.Max.X, Box.Min.Y) };
	DrawLoop(BoxCorners, FColor::Green);

	const FVector2D GroundFocus = View.ToScreenAxes(Focus);
	FVector2D Zone[4];
	View.GetSafeZone(GroundFocus, Distance, Zone);
	DrawLoop(Zone, FColor::Yellow);
	View.GetSafeZone(GroundFocus, Profile.MaxDistance, Zone);
	DrawLoop(Zone, FColor::Red);

	DrawDebugSphere(World, Focus, 25.f, 12, FColor::White, false, -1.f, SDPG_Foreground, 4.f);
	UWB_DebugTextSubsystem::DrawDebugText(this, Focus, FString::Printf(TEXT("Hub camera: %d framed, %d left out\ndistance %.0f -> %.0f (%.0f to %.0f)"),
		FramedPawns.Num(), LeftOut, Distance, WantedDistance, Profile.MinDistance, Profile.MaxDistance));
#endif
}

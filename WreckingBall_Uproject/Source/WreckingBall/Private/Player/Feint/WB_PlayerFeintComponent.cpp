#include "Player/Feint/WB_PlayerFeintComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Ball/Dribble/WB_BallDribbleComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Grab/WB_GrabLibrary.h"
#include "Grab/WB_GrabTags.h"
#include "Kismet/GameplayStatics.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Match/WB_TeamLibrary.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Player/Feint/WB_PlayerFeintProfile.h"
#include "Player/Hit/WB_PlayerHitComponent.h"
#include "Player/State/WB_PlayerStateComponent.h"
#include "Player/State/WB_PlayerStateTags.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBPlayerFeint, Log, All);

UWB_PlayerFeintComponent::UWB_PlayerFeintComponent()
{
	// Ticks only during a feint and its exit blend, before the movement component (the exit blend sets its velocity).
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UWB_PlayerFeintComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (Owner)
	{
		PlayerState = Owner->FindComponentByClass<UWB_PlayerStateComponent>();
		Commands = Owner->FindComponentByClass<UWB_PlayerCommandComponent>();
		Dribble = Owner->FindComponentByClass<UWB_BallDribbleComponent>();
		if (const ACharacter* Character = Cast<ACharacter>(Owner); Character && Character->GetCharacterMovement())
		{
			// The movement ticks after this component: the exit blend velocity is used in the same frame.
			Character->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
		}
	}
	if (PlayerState)
	{
		PlayerState->OnPlayerStateChanged.AddDynamic(this, &UWB_PlayerFeintComponent::HandlePlayerStateChanged);
	}
	else
	{
		UE_LOG(LogWBPlayerFeint, Warning, TEXT("%s: UWB_PlayerFeintComponent needs a UWB_PlayerStateComponent on the same actor."), *GetNameSafe(Owner));
	}
}

const UWB_PlayerFeintProfile* UWB_PlayerFeintComponent::GetActiveFeintProfile() const
{
	if (!FeintProfile && !bWarnedNoProfile)
	{
		bWarnedNoProfile = true;
		UE_LOG(LogWBPlayerFeint, Warning, TEXT("%s: no FeintProfile on %s (DA_PlayerFeint_Default expected). The feint is refused."), *GetNameSafe(GetOwner()), *GetName());
	}
	return FeintProfile.Get();
}

float UWB_PlayerFeintComponent::GetFeintProgress() const
{
	return (bFeinting && Duration > UE_KINDA_SMALL_NUMBER) ? FMath::Clamp(Elapsed / Duration, 0.f, 1.f) : 0.f;
}

// ---- Request ----

bool UWB_PlayerFeintComponent::PassesFeintRules() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const UWorld* World = GetWorld();
	if (bFeinting || !Pawn || !World || !PlayerState || !GetActiveFeintProfile())
	{
		return false;
	}
	// The ball carrier only (an object in the hands is not enough).
	if (!PlayerState->CurrentHolding.MatchesTagExact(WBTags::Player_Holding_Ball))
	{
		return false;
	}
	if (World->GetTimeSeconds() < NextFeintTime)
	{
		return false;
	}
	if (Commands && Commands->IsExhausted())
	{
		return false;
	}
	// The goalkeeper holding the ball never feints (devis feinte, rule 1).
	if (const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this); Roster && Roster->IsGoalkeeper(Pawn))
	{
		return false;
	}
	return true;
}

bool UWB_PlayerFeintComponent::CanFeintNow() const
{
	return PassesFeintRules() && PlayerState->CanEnterState(WBTags::Player_State_Feinting);
}

bool UWB_PlayerFeintComponent::RequestFeint()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	// The move input is already camera-relative (RequestMove): its world direction is the stick.
	return Pawn && StartFeint(Pawn->GetLastMovementInputVector().GetSafeNormal2D());
}

bool UWB_PlayerFeintComponent::RequestFeintToward(FVector WorldDirection)
{
	return StartFeint(WorldDirection.GetSafeNormal2D());
}

FVector UWB_PlayerFeintComponent::FindTurnAxis() const
{
	const AActor* Owner = GetOwner();
	const UWB_PlayerFeintProfile* Profile = GetActiveFeintProfile();
	const FVector Forward = Owner->GetActorForwardVector().GetSafeNormal2D();
	UWorld* World = GetWorld();
	if (!Profile || !World)
	{
		return Forward;
	}
	const FVector From = Owner->GetActorLocation();
	const float CosCone = FMath::Cos(FMath::DegreesToRadians(Profile->FeintEnemyConeAngle));
	float BestDistSq = FMath::Square(Profile->FeintEnemyConeDistance);
	FVector Best = Forward;
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Other = *It;
		if (Other == Owner || !Other->FindComponentByClass<UWB_PlayerStateComponent>() || UWB_TeamLibrary::AreTeammates(Owner, Other))
		{
			continue;
		}
		const FVector To = Other->GetActorLocation() - From;
		const FVector FlatTo(To.X, To.Y, 0.f);
		const float DistSq = FlatTo.SizeSquared();
		if (DistSq > BestDistSq || DistSq < UE_KINDA_SMALL_NUMBER)
		{
			continue;
		}
		const FVector Dir = FlatTo.GetSafeNormal();
		if (FVector::DotProduct(Dir, Forward) < CosCone)
		{
			continue;
		}
		BestDistSq = DistSq;
		Best = Dir;
	}
	return Best;
}

bool UWB_PlayerFeintComponent::StartFeint(const FVector& Direction)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !Character->GetCapsuleComponent() || !PassesFeintRules())
	{
		return false;
	}
	const UWB_PlayerFeintProfile* Profile = GetActiveFeintProfile();
	if (!PlayerState->TryEnterState(WBTags::Player_State_Feinting))
	{
		return false;
	}

	ClearBuffer();
	bExitBlending = false;

	// Direction: the stick, or straight ahead at rest.
	const FVector Forward = Character->GetActorForwardVector().GetSafeNormal2D();
	FeintDirection = Direction.IsNearlyZero() ? Forward : Direction;

	// Turn direction (rule 8): right of the axis (enemy in front, or the facing) = clockwise, left = counterclockwise, straight on it = clockwise.
	const FVector Axis = FindTurnAxis();
	const float FromAxis = FMath::FindDeltaAngleDegrees(Axis.Rotation().Yaw, FeintDirection.Rotation().Yaw);
	RotationSign = (FMath::Abs(FromAxis) < Profile->FeintStraightAngleThreshold || FromAxis > 0.f) ? 1.f : -1.f;

	// One full turn (user decision 2026-11-29: 360 degrees), plus the short correction from the start facing to the feint direction.
	StartYaw = Character->GetActorRotation().Yaw;
	TotalTurn = RotationSign * 360.f + FMath::FindDeltaAngleDegrees(StartYaw, FeintDirection.Rotation().Yaw);

	Duration = FMath::Max(Profile->FeintDuration, 0.05f);
	Elapsed = 0.f;
	DistanceDone = 0.f;
	LastDistanceShare = 0.f;
	FeintVelocity = FVector::ZeroVector;
	bBallTouchPlayed = false;
	bInvulnerable = Profile->EvaluateRotation(0.f) >= Profile->FeintImmunityStart && Profile->EvaluateRotation(0.f) <= Profile->FeintImmunityEnd;

	// Scripted move and turn (same method as the Dash: swept SetActorLocation). No gravity, no input, no automatic rotation meanwhile.
	if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
	{
		bOrientRotationToMovementBefore = Movement->bOrientRotationToMovement;
		bUseControllerDesiredRotationBefore = Movement->bUseControllerDesiredRotation;
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = false;
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Flying);
	}
	bUseControllerRotationYawBefore = Character->bUseControllerRotationYaw;
	Character->bUseControllerRotationYaw = false;

	// The ball stays at the feet: locked dribble (the dribble already makes the capsule ignore its own ball).
	IgnoredActors.Reset();
	if (Dribble)
	{
		Dribble->SetForcedLock(true, FVector::ZeroVector);
	}

	// Pivot on the ball (user request 2026-11-29): the player steps over the ball, then turns on the spot right above it; the ball passes through the capsule.
	bPivotOnBall = false;
	if (const UPrimitiveComponent* Ball = Dribble ? Dribble->GetDribbledBody() : nullptr; Ball && Profile->bFeintPivotOnBall)
	{
		const FVector Location = Character->GetActorLocation();
		BallOrigin = FVector(Ball->Bounds.Origin.X, Ball->Bounds.Origin.Y, Location.Z);
		PivotOffset = FVector(Location.X - BallOrigin.X, Location.Y - BallOrigin.Y, 0.f);
		bPivotOnBall = true;
		Dribble->SetPassThroughCarrier(true);
		Dribble->SetForcedTarget(true, BallOrigin);
	}

	// Cosmetic key pose (user request 2026-11-29): held in the slot, blended in while stepping over the ball, out while stepping off.
	PoseMontage.Reset();
	bPoseBlendingOut = false;
	if (Profile->FeintPoseAnim && Character->GetMesh())
	{
		if (UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance())
		{
			const float BlendIn = FMath::Max(Profile->FeintPivotEnterShare * Duration, 0.01f);
			const float BlendOut = FMath::Max(Profile->FeintPivotExitShare * Duration, 0.01f);
			// Looped many times: the code stops it (StopPoseMontage) at the start of the step off, or when the feint is cut short.
			PoseMontage = Anim->PlaySlotAnimationAsDynamicMontage(Profile->FeintPoseAnim, Profile->FeintAnimSlot, BlendIn, BlendOut, 1.f, 1000);
		}
	}
	if (IsValid(Profile->FeintStartSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Profile->FeintStartSound, Character->GetActorLocation());
	}

	bFeinting = true;
	RefreshTickEnabled();
	UE_LOG(LogWBPlayerFeint, Verbose, TEXT("%s feints (%s, %.0f deg)."), *GetNameSafe(Character), RotationSign > 0.f ? TEXT("clockwise") : TEXT("counterclockwise"), TotalTurn);
	OnFeintStarted.Broadcast(RotationSign > 0.f);
	return true;
}

// ---- Tick ----

void UWB_PlayerFeintComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bExitBlending)
	{
		TickExitBlend(DeltaTime);
	}
	if (!bFeinting)
	{
		RefreshTickEnabled();
		return;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UWB_PlayerFeintProfile* Profile = GetActiveFeintProfile();
	if (!Character || !Profile)
	{
		EndFeint(false);
		return;
	}

	Elapsed = FMath::Min(Elapsed + DeltaTime, Duration);
	const float Alpha = Elapsed / Duration;

	// Move: share of FeintDistance along the speed curve.
	const float DistanceShare = Profile->EvaluateDistance(Alpha);
	const float Step = (DistanceShare - LastDistanceShare) * Profile->FeintDistance;
	LastDistanceShare = DistanceShare;
	FeintVelocity = DeltaTime > UE_KINDA_SMALL_NUMBER ? FeintDirection * (Step / DeltaTime) : FVector::ZeroVector;
	const float Turn = Profile->EvaluateRotation(Alpha);

	if (bPivotOnBall)
	{
		// The ball goes straight along the feint; the player closes its start offset (steps over the ball), then stays right above it.
		const FVector BallPoint = BallOrigin + FeintDirection * (Profile->FeintDistance * DistanceShare);
		const float Enter = Profile->FeintPivotEnterShare > UE_KINDA_SMALL_NUMBER ? FMath::Clamp(Alpha / Profile->FeintPivotEnterShare, 0.f, 1.f) : 1.f;
		// End of the feint: the player steps off backward along the feint, so the ball ends in front of the feet at its start distance.
		const float ExitShare = Profile->FeintPivotExitShare;
		const float Exit = ExitShare > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((Alpha - (1.f - ExitShare)) / ExitShare, 0.f, 1.f) : 0.f;
		const FVector Target = BallPoint + PivotOffset * (1.f - FMath::InterpEaseInOut(0.f, 1.f, Enter, 2.f))
			- FeintDirection * (PivotOffset.Size2D() * FMath::InterpEaseInOut(0.f, 1.f, Exit, 2.f));
		const FVector Current = Character->GetActorLocation();
		const FVector Delta(Target.X - Current.X, Target.Y - Current.Y, 0.f);
		if (!Delta.IsNearlyZero() && !MoveFeint(Delta))
		{
			return; // Bounced off a surface: the feint is over (Recoiling).
		}
		if (!bFeinting)
		{
			return;
		}
		// Walked around a player: the ball path shifts with the player.
		const FVector Actual = Character->GetActorLocation();
		BallOrigin += FVector(Actual.X - Target.X, Actual.Y - Target.Y, 0.f);
		if (Dribble)
		{
			Dribble->SetForcedTarget(true, BallOrigin + FeintDirection * (Profile->FeintDistance * DistanceShare));
		}
	}
	else
	{
		if (!FMath::IsNearlyZero(Step) && !MoveFeint(FeintDirection * Step))
		{
			return; // Bounced off a surface: the feint is over (Recoiling).
		}
		if (!bFeinting)
		{
			return; // A hit during the move ended it.
		}
	}
	DistanceDone += Step;

	// Turn: driven by the code, the immunity follows the same progress.
	Character->SetActorRotation(FRotator(0.f, StartYaw + TotalTurn * Turn, 0.f));
	bInvulnerable = Turn >= Profile->FeintImmunityStart && Turn <= Profile->FeintImmunityEnd;

	if (Dribble)
	{
		Dribble->SetForcedLock(true, FeintVelocity);
	}
	// Key pose: blends out during the step off the ball (FeintPivotExitShare), so it is gone when the feint ends.
	if (!bPoseBlendingOut && Alpha >= 1.f - Profile->FeintPivotExitShare)
	{
		StopPoseMontage(FMath::Max(Profile->FeintPivotExitShare * Duration, 0.01f));
	}

	if (!bBallTouchPlayed && Alpha >= Profile->FeintBallTouchFraction)
	{
		bBallTouchPlayed = true;
		if (IsValid(Profile->FeintBallTouchSound))
		{
			UGameplayStatics::PlaySoundAtLocation(this, Profile->FeintBallTouchSound, Character->GetActorLocation());
		}
	}

#if ENABLE_DRAW_DEBUG
	if (bDebugDrawFeint)
	{
		const FVector Location = Character->GetActorLocation();
		DrawDebugDirectionalArrow(GetWorld(), Location, Location + FeintDirection * 100.f, 20.f, FColor::Cyan, false, 0.f, 0, 2.f);
		DrawDebugCircle(GetWorld(), Location, Character->GetCapsuleComponent()->GetScaledCapsuleRadius() + 10.f, 24, bInvulnerable ? FColor::Yellow : FColor::White,
			false, 0.f, 0, 2.f, FVector::ForwardVector, FVector::RightVector, false);
	}
#endif

	if (Alpha >= 1.f)
	{
		EndFeint(true);
	}
}

bool UWB_PlayerFeintComponent::MoveFeint(const FVector& Delta)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UWB_PlayerFeintProfile* Profile = GetActiveFeintProfile();
	FVector Remaining = Delta;
	// A few tries per frame: each obstacle walked around or through lets the rest of the step go on.
	for (int32 Try = 0; Try < 3 && !Remaining.IsNearlyZero(); ++Try)
	{
		FHitResult Hit;
		Character->SetActorLocation(Character->GetActorLocation() + Remaining, true, &Hit);
		if (!Hit.bBlockingHit)
		{
			return true;
		}
		Remaining *= (1.f - Hit.Time);
		AActor* HitActor = Hit.GetActor();
		const FVector Normal = Hit.ImpactNormal.GetSafeNormal2D();

		// Another player standing on the path: walk around it (rule 12), along its capsule; nearly head-on, step aside on the turn side.
		if (HitActor && HitActor->FindComponentByClass<UWB_PlayerHitComponent>())
		{
			FVector Slide = Remaining - FVector::DotProduct(Remaining, Normal) * Normal;
			const float HeadOn = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(FeintDirection, -Normal), -1.f, 1.f)));
			if (Normal.IsNearlyZero() || HeadOn < Profile->FeintAvoidHeadOnAngle)
			{
				const FVector Side = FVector::CrossProduct(FVector::UpVector, FeintDirection) * RotationSign;
				Slide = Side * Remaining.Size();
			}
			Remaining = Slide;
			continue;
		}

		// A ball or a small simulated object: walked through (the physics pushes it). Medium or bigger: a wall.
		UPrimitiveComponent* HitComponent = Hit.GetComponent();
		if (HitActor && HitComponent && HitComponent->IsSimulatingPhysics())
		{
			int32 Rank = UWB_GrabLibrary::GetObjectSizeRank(UWB_GrabLibrary::GetObjectSizeTag(HitActor));
			if (Rank < 0)
			{
				Rank = UWB_GrabLibrary::GetObjectSizeRank(WBTags::Object_Size_Small); // No size: Small (user decision 2026-11-29).
			}
			if (Rank < UWB_GrabLibrary::GetObjectSizeRank(Profile->FeintBlockingMinObjectSize))
			{
				IgnoreDuringFeint(HitActor);
				continue;
			}
		}

		// Wall, destructible or big object (rule 11): bounce like the Dash on a wall that holds, always Recoiling, ball kept, no damage.
		UWB_PlayerHitComponent* HitComp = Character->FindComponentByClass<UWB_PlayerHitComponent>();
		if (HitComp && HitComp->ApplyFeintRecoil(HitActor, Hit.ImpactNormal, FeintDirection, DistanceDone))
		{
			OnFeintSurfaceHit.Broadcast(HitActor, Hit.ImpactNormal);
			return false;
		}
		// Floor or edge (no bounce): slide along it for the rest of the step.
		Remaining = Remaining - FVector::DotProduct(Remaining, Hit.ImpactNormal) * Hit.ImpactNormal;
		Remaining.Z = 0.f;
	}
	return true;
}

void UWB_PlayerFeintComponent::StopPoseMontage(float BlendOutTime)
{
	bPoseBlendingOut = true;
	UAnimMontage* Montage = PoseMontage.Get();
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Montage || !Character || !Character->GetMesh())
	{
		return;
	}
	if (UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance())
	{
		Anim->Montage_Stop(BlendOutTime, Montage);
	}
}

void UWB_PlayerFeintComponent::IgnoreDuringFeint(AActor* Actor)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	// The dribbled ball is ignored by the dribble itself: never touched here, or the end of the feint would undo it.
	if (!Actor || !Character || !Character->GetCapsuleComponent() || IgnoredActors.Contains(Actor) || (Dribble && Dribble->GetDribbledBall() == Actor))
	{
		return;
	}
	Character->GetCapsuleComponent()->IgnoreActorWhenMoving(Actor, true);
	IgnoredActors.Add(Actor);
}

void UWB_PlayerFeintComponent::EndFeint(bool bReturnToFree)
{
	if (!bFeinting)
	{
		return;
	}
	bFeinting = false;
	bInvulnerable = false;

	const UWB_PlayerFeintProfile* Profile = GetActiveFeintProfile();
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (Character)
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->bOrientRotationToMovement = bOrientRotationToMovementBefore;
			Movement->bUseControllerDesiredRotation = bUseControllerDesiredRotationBefore;
			if (Movement->MovementMode == MOVE_Flying)
			{
				Movement->SetMovementMode(MOVE_Walking); // Back on the ground (falls by itself when there is no floor).
			}
		}
		Character->bUseControllerRotationYaw = bUseControllerRotationYawBefore;

		if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			for (const TWeakObjectPtr<AActor>& Ignored : IgnoredActors)
			{
				if (AActor* Actor = Ignored.Get())
				{
					Capsule->IgnoreActorWhenMoving(Actor, false);
				}
			}
		}
		// Cut short (hit, wall, goal): the key pose goes away quickly. Completed: it is already blending out.
		if (!bPoseBlendingOut)
		{
			StopPoseMontage(0.1f);
		}
	}
	IgnoredActors.Reset();
	if (Dribble)
	{
		Dribble->SetForcedLock(false, FVector::ZeroVector);
		Dribble->SetPassThroughCarrier(false);
	}
	bPivotOnBall = false;
	if (const UWorld* World = GetWorld(); World && Profile)
	{
		NextFeintTime = World->GetTimeSeconds() + Profile->FeintCooldown;
	}

	if (bReturnToFree && PlayerState)
	{
		// Exit (rule 10): linear blend from the feint speed to the normal speed.
		ExitVelocity = FeintVelocity;
		ExitElapsed = 0.f;
		bExitBlending = Profile && Profile->FeintExitBlendDuration > UE_KINDA_SMALL_NUMBER;
		if (Character && Character->GetCharacterMovement() && !bExitBlending)
		{
			Character->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		}
		TGuardValue<bool> Guard(bChangingStateItself, true);
		PlayerState->ChangePlayerState(WBTags::Player_State_Free);
		if (BufferedAction != EBufferedAction::None)
		{
			ScheduleBuffer();
		}
	}
	RefreshTickEnabled();
	OnFeintFinished.Broadcast(bReturnToFree);
}

void UWB_PlayerFeintComponent::TickExitBlend(float DeltaTime)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UWB_PlayerFeintProfile* Profile = GetActiveFeintProfile();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || !Profile || !PlayerState || !PlayerState->IsInState(WBTags::Player_State_Free))
	{
		bExitBlending = false;
		return;
	}
	ExitElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(ExitElapsed / Profile->FeintExitBlendDuration, 0.f, 1.f);
	// Normal speed: the stick (last move input, already scaled by the state and possession multipliers) at the current walk or sprint speed.
	const FVector Input = Character->GetLastMovementInputVector().GetClampedToMaxSize(1.f);
	const FVector Target = FVector(Input.X, Input.Y, 0.f) * Movement->MaxWalkSpeed;
	const FVector Blended = FMath::Lerp(ExitVelocity, Target, Alpha);
	Movement->Velocity = FVector(Blended.X, Blended.Y, Movement->Velocity.Z);
	if (Alpha >= 1.f)
	{
		bExitBlending = false;
	}
}

void UWB_PlayerFeintComponent::RefreshTickEnabled()
{
	SetComponentTickEnabled(bFeinting || bExitBlending);
}

void UWB_PlayerFeintComponent::HandlePlayerStateChanged(FGameplayTag OldState, FGameplayTag NewState)
{
	if (bChangingStateItself)
	{
		return;
	}
	// Another state cut the feint short (wall bounce, hit, goal, Disabled): stop right there, the new state takes over.
	if (OldState == WBTags::Player_State_Feinting && bFeinting)
	{
		EndFeint(false);
	}
	if (BufferedAction == EBufferedAction::None)
	{
		return;
	}
	// A remembered kick or pass waits for the end of a bounce (Recoiling) and is cancelled by any other outcome (rule 18: Down, Disabled...).
	if (NewState == WBTags::Player_State_Free)
	{
		ScheduleBuffer();
	}
	else if (NewState != WBTags::Player_State_Recoiling)
	{
		ClearBuffer();
	}
}

// ---- Buffered kick / pass ----

bool UWB_PlayerFeintComponent::BufferKickPress()
{
	if (!bFeinting || !GetWorld())
	{
		return false;
	}
	// The last press wins: a kick replaces a remembered pass.
	ClearBuffer();
	BufferedAction = EBufferedAction::Kick;
	BufferPressTime = GetWorld()->GetTimeSeconds();
	return true;
}

bool UWB_PlayerFeintComponent::BufferKickRelease()
{
	if (BufferedAction != EBufferedAction::Kick || bBufferReleased || !GetWorld())
	{
		return false;
	}
	bBufferReleased = true;
	BufferReleaseTime = GetWorld()->GetTimeSeconds();
	return true;
}

bool UWB_PlayerFeintComponent::BufferPassPress(APlayerController* PlayerController)
{
	if (!bFeinting || !PlayerController || !GetWorld())
	{
		return false;
	}
	ClearBuffer();
	BufferedAction = EBufferedAction::Pass;
	BufferedPassController = PlayerController;
	BufferPressTime = GetWorld()->GetTimeSeconds();
	return true;
}

bool UWB_PlayerFeintComponent::BufferPassRelease(APlayerController* PlayerController)
{
	if (BufferedAction != EBufferedAction::Pass || bBufferReleased || BufferedPassController.Get() != PlayerController || !GetWorld())
	{
		return false;
	}
	bBufferReleased = true;
	BufferReleaseTime = GetWorld()->GetTimeSeconds();
	return true;
}

void UWB_PlayerFeintComponent::ClearBuffer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BufferTimer);
	}
	BufferedAction = EBufferedAction::None;
	bBufferReleased = false;
	BufferedPassController.Reset();
}

void UWB_PlayerFeintComponent::ScheduleBuffer()
{
	UWorld* World = GetWorld();
	const UWB_PlayerFeintProfile* Profile = GetActiveFeintProfile();
	if (!World || !Profile)
	{
		ClearBuffer();
		return;
	}
	if (Profile->FeintActionBufferDelay <= UE_KINDA_SMALL_NUMBER)
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UWB_PlayerFeintComponent::ExecuteBuffer));
		return;
	}
	World->GetTimerManager().SetTimer(BufferTimer, FTimerDelegate::CreateUObject(this, &UWB_PlayerFeintComponent::ExecuteBuffer), Profile->FeintActionBufferDelay, false);
}

void UWB_PlayerFeintComponent::ExecuteBuffer()
{
	const UWorld* World = GetWorld();
	APawn* Pawn = Cast<APawn>(GetOwner());
	const EBufferedAction Action = BufferedAction;
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	const float HeldSeconds = static_cast<float>((bBufferReleased ? BufferReleaseTime : Now) - BufferPressTime);
	const bool bReleased = bBufferReleased;
	APlayerController* PassController = BufferedPassController.Get();
	ClearBuffer();

	// The ball must still be there (a hit may have taken it) and the player Free.
	if (!Pawn || !PlayerState || !PlayerState->IsInState(WBTags::Player_State_Free) || !PlayerState->CurrentHolding.MatchesTagExact(WBTags::Player_Holding_Ball))
	{
		return;
	}
	if (Action == EBufferedAction::Kick)
	{
		OnBufferedKick.Broadcast(HeldSeconds, bReleased);
		return;
	}
	if (Action == EBufferedAction::Pass && PassController)
	{
		// Same path as the button: target picked now, with the stick of this moment. A charged pass starts with the charge already held.
		UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this);
		if (!Roster || !Roster->SwitchOrPass(PassController))
		{
			return;
		}
		if (Commands && Commands->IsChargingPass())
		{
			Commands->SetPassChargeHeldTime(HeldSeconds);
			if (bReleased)
			{
				Roster->ReleaseSwitchOrPass(PassController);
			}
		}
	}
}

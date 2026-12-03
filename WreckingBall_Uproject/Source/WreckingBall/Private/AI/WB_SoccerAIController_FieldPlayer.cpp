// Field player of the 4v4 (devis IA champ): start of BT_FieldPlayer, debug pause, helpers of the BT tasks.

#include "AI/WB_SoccerAIController_Base.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/Team/WB_TeamCoordinatorComponent.h"
#include "AI/WB_SoccerAIProfile.h"
#include "Ball/WB_BallPossessionSubsystem.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BrainComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Match/Format/WB_MatchFormatData.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/CapsuleComponent.h"
#include "AI/FieldPlayer/WB_FieldAIMeasureLibrary.h"
#include "EngineUtils.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Player/State/WB_PlayerStateComponent.h"

void AWB_SoccerAIController_Base::TryStartFieldTree()
{
	// Technical cadence of the check until the roster is built: once per second.
	NextFieldTreeCheck = GetWorld()->GetTimeSeconds() + 1.0;

	APawn* Me = GetPawn();
	const UWB_SoccerAIProfile* Profile = GetActiveProfile();
	if (!Me || !Profile)
	{
		return;
	}
	const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this);
	if (!Roster || !Roster->IsRosterBuilt())
	{
		return;
	}
	const UWB_MatchFormatData* Format = Roster->GetMatchFormat();
	// 4v4 only (rule 6): a format with a dedicated goalkeeper, a field place, no forced role (gyms).
	if (!Format || !Format->bHasDedicatedGoalkeeper || Roster->IsGoalkeeper(Me) || GetForcedRole().IsValid())
	{
		return;
	}
	UBehaviorTree* Tree = Profile->FieldPlayer.BehaviorTree.LoadSynchronous();
	if (!Tree)
	{
		// No silent fallback: without its tree the field AI stays off and the bot keeps the intent brain.
		if (!bWarnedNoFieldTree)
		{
			bWarnedNoFieldTree = true;
			UE_LOG(LogTemp, Warning, TEXT("%s: bUseFieldPlayerBehaviorTree is on but AIProfile FieldPlayer.BehaviorTree is empty (BT_FieldPlayer expected). Field AI off."), *GetName());
		}
		return;
	}
	if (!RunBehaviorTree(Tree))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: BT_FieldPlayer could not start (Blackboard missing?). Field AI off."), *GetName());
		return;
	}
	bFieldTreeActive = true;
	ResetBrain();
	Commands->StopMoving();
	Commands->SetSprinting(false);

	if (UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this))
	{
		Debug->RegisterFieldBot(this, Tree);
	}
	if (UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, GetTeamIndex()))
	{
		Coordinator->RegisterFieldBot(this);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no team coordinator for team %d: BT_FieldPlayer runs without Blackboard keys."), *GetName(), GetTeamIndex());
	}
}

void AWB_SoccerAIController_Base::StopFieldTree()
{
	if (!bFieldTreeActive)
	{
		return;
	}
	bFieldTreeActive = false;
	bDebugPaused = false;
	if (BrainComponent)
	{
		BrainComponent->StopLogic(TEXT("Unpossess"));
	}
	if (UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, GetTeamIndex()))
	{
		Coordinator->UnregisterFieldBot(this);
	}
	if (UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this))
	{
		Debug->UnregisterFieldBot(this);
	}
}

void AWB_SoccerAIController_Base::RestartFieldTree()
{
	if (bFieldTreeActive && !bDebugPaused)
	{
		if (UBehaviorTreeComponent* Tree = Cast<UBehaviorTreeComponent>(BrainComponent))
		{
			Tree->RestartTree();
		}
	}
}

void AWB_SoccerAIController_Base::SetDebugPaused(bool bPaused)
{
	if (bDebugPaused == bPaused)
	{
		return;
	}
	bDebugPaused = bPaused;
	if (bPaused)
	{
		// Inanimate: stops at once and stands idle. Nothing is dropped: the ball and the held object stay.
		if (Commands)
		{
			Commands->StopMoving();
			Commands->SetSprinting(false);
			Commands->CancelPassCharge();
		}
		PathPoints.Reset();
		if (BrainComponent)
		{
			BrainComponent->PauseLogic(TEXT("Debug pause"));
		}
		return;
	}
	if (BrainComponent)
	{
		BrainComponent->ResumeLogic(TEXT("Debug pause"));
	}
	// Resumed: evaluates its situation again from the root.
	RestartFieldTree();
}

bool AWB_SoccerAIController_Base::IsBuildingShield() const
{
	return IsGoalkeeping() && (KeeperTask == EWB_KeeperTask::Patrol || KeeperTask == EWB_KeeperTask::Fetch || KeeperTask == EWB_KeeperTask::Place);
}

bool AWB_SoccerAIController_Base::FieldMoveTo(const FVector& Target, bool bSprint, float Acceptance)
{
	ACharacter* Me = GetCharacter();
	const UWB_SoccerAIProfile* Profile = GetActiveProfile();
	if (!Me || !Commands || !Profile)
	{
		return false;
	}
	const float Radius = Acceptance >= 0.f ? Acceptance : Profile->AcceptanceRadius;
	if (FVector::Dist2D(Me->GetActorLocation(), Target) <= Radius)
	{
		FieldStop();
		return true;
	}
	Commands->SetSprinting(bSprint);
	MoveTowardLocation(Me, Target);

	// Blocked path (lot 9): almost no progress during PathBlockedTime -> look for a physics object in the way.
	const FWB_FieldPlayerAISettings& Settings = Profile->FieldPlayer;
	const double Now = GetWorld()->GetTimeSeconds();
	FieldMoveTarget = Target;
	if (FieldProgressTime < 0.0)
	{
		FieldProgressLocation = Me->GetActorLocation();
		FieldProgressTime = Now;
	}
	else if (Now - FieldProgressTime >= Settings.PathBlockedTime)
	{
		if (!PathBlocker.IsValid() && FVector::Dist2D(Me->GetActorLocation(), FieldProgressLocation) < Settings.PathBlockedMinProgress)
		{
			CheckFieldPathBlocked(Me, Target);
		}
		FieldProgressLocation = Me->GetActorLocation();
		FieldProgressTime = Now;
	}
	return false;
}

void AWB_SoccerAIController_Base::FieldStop()
{
	if (Commands)
	{
		Commands->StopMoving();
		Commands->SetSprinting(false);
	}
	FieldProgressTime = -1.0;
}

void AWB_SoccerAIController_Base::CheckFieldPathBlocked(const ACharacter* Me, const FVector& Target)
{
	const UWB_SoccerAIProfile* Profile = GetActiveProfile();
	if (!Me || !Profile || PlayerStateComp->IsHoldingAnything())
	{
		return;
	}
	// Capsule-wide sweep toward the next point of the path (or the target), PathBlockProbeDistance long.
	const FVector Start = Me->GetActorLocation();
	const FVector Next = PathPoints.IsValidIndex(PathIndex) ? PathPoints[PathIndex] : Target;
	const FVector Direction = (Next - Start).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		return;
	}
	const float Radius = Me->GetCapsuleComponent()->GetScaledCapsuleRadius();
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBFieldPathBlocked), false, Me);
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Start, Start + Direction * Profile->FieldPlayer.PathBlockProbeDistance, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(Radius), Params);

	// Priority of the design: Large, XLarge, then Medium (Small and smaller are pushed through).
	AActor* Best = nullptr;
	int32 BestPriority = INDEX_NONE;
	for (const FHitResult& Hit : Hits)
	{
		AActor* Actor = Hit.GetActor();
		const UPrimitiveComponent* Body = Hit.GetComponent();
		if (!Actor || Cast<APawn>(Actor) || !Body || !Body->IsSimulatingPhysics())
		{
			continue;
		}
		const int32 Rank = GetCachedSizeRank(Actor);
		const int32 Priority = Rank == 3 ? 3 : (Rank == 4 ? 2 : (Rank == 2 ? 1 : INDEX_NONE));
		if (Priority > BestPriority)
		{
			Best = Actor;
			BestPriority = Priority;
		}
	}
	if (Best)
	{
		PathBlocker = Best;
	}
}

AActor* AWB_SoccerAIController_Base::FindSeenObject(int32 MinRank, int32 MaxRank, const FVector& Center, float Radius) const
{
	const APawn* Me = GetPawn();
	if (!Me)
	{
		return nullptr;
	}
	// Objects held by a player are not candidates.
	TSet<const AActor*> Held;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (const AActor* Object = UWB_FieldAIMeasureLibrary::GetHeldObject(*It))
		{
			Held.Add(Object);
		}
	}
	AActor* Best = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();
	for (const FWB_SeenObject& Seen : SeenObjects)
	{
		AActor* Actor = Seen.Actor.Get();
		if (!Actor || Seen.SizeRank < MinRank || Seen.SizeRank > MaxRank || Held.Contains(Actor))
		{
			continue;
		}
		const FVector Location = Actor->GetActorLocation();
		if (Radius > 0.f && FVector::Dist2D(Location, Center) > Radius)
		{
			continue;
		}
		const double DistSq = FVector::DistSquared2D(Location, Me->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Actor;
		}
	}
	return Best;
}

float AWB_SoccerAIController_Base::FieldTurnToward(const FVector& Direction, float DeltaSeconds)
{
	ACharacter* Me = GetCharacter();
	return (Me && Commands && GetActiveProfile()) ? TurnToward(Me, Direction, DeltaSeconds) : 0.f;
}

void AWB_SoccerAIController_Base::FieldStartCharge(const FVector& Facing, float ChargeSeconds)
{
	if (!Commands || bCharging)
	{
		return;
	}
	ChargeFacing = Facing.GetSafeNormal2D();
	bChargeFacingOverride = true;
	ChargeTarget = FMath::Max(0.f, ChargeSeconds);
	ChargeElapsed = 0.f;
	bCharging = true;
	Commands->StopMoving();
	Commands->SetFacingDirection(ChargeFacing);
	Commands->KickPress();
}

FVector AWB_SoccerAIController_Base::ComputePassReceivePoint(const AActor* Ball) const
{
	const ACharacter* Me = GetCharacter();
	if (!Me || !Ball || !GetActiveProfile())
	{
		return Me ? Me->GetActorLocation() : FVector::ZeroVector;
	}
	const UPrimitiveComponent* Body = UWB_BallPossessionSubsystem::FindBallBody(Ball);
	const FVector BallLocation = Body ? Body->Bounds.Origin : Ball->GetActorLocation();
	const FVector BallVelocity = Body ? Body->GetComponentVelocity() : Ball->GetVelocity();
	return GetPassInterceptPoint(Me, BallLocation, BallVelocity);
}

#include "AI/FieldPlayer/WB_FieldAIMeasureLibrary.h"

#include "Ball/WB_BallPossessionSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Grab/WB_GrabLibrary.h"
#include "Impact/Destructible/Door/WB_HingedDoorComponent.h"
#include "Impact/Destructible/WB_DestructibleLibrary.h"
#include "Match/WB_TeamGoalComponent.h"
#include "Match/WB_TeamLibrary.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

namespace
{
	const UWorld* WorldOf(const UObject* WorldContextObject)
	{
		return GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	}

	/** Object types the measures trace: the shield objects and the movable props. */
	FCollisionObjectQueryParams ObjectQueryParams(bool bWithPawns)
	{
		FCollisionObjectQueryParams Params;
		Params.AddObjectTypesToQuery(ECC_WorldDynamic);
		Params.AddObjectTypesToQuery(ECC_PhysicsBody);
		if (bWithPawns)
		{
			Params.AddObjectTypesToQuery(ECC_Pawn);
		}
		return Params;
	}
}

float UWB_FieldAIMeasureLibrary::MeasureGoalCoverage(const UObject* WorldContextObject, const UWB_TeamGoalComponent* Goal, int32 Columns, int32 Rows, float TraceLength,
	AActor* IgnoreActor, TArray<FWB_AIRay>& OutRays, int32& OutLargeBlockers, int32& OutMediumBlockers)
{
	OutRays.Reset();
	return MeasureGoalCoverageWithRanks(WorldOf(WorldContextObject), Goal, Columns, Rows, TraceLength, IgnoreActor,
		[](AActor* Actor) { return GetActorSizeRank(Actor); }, &OutRays, OutLargeBlockers, OutMediumBlockers);
}

float UWB_FieldAIMeasureLibrary::MeasureGoalCoverageWithRanks(const UWorld* World, const UWB_TeamGoalComponent* Goal, int32 Columns, int32 Rows, float TraceLength,
	const AActor* IgnoreActor, TFunctionRef<int32(AActor*)> RankOf, TArray<FWB_AIRay>* OutRays, int32& OutLargeBlockers, int32& OutMediumBlockers)
{
	OutLargeBlockers = 0;
	OutMediumBlockers = 0;
	if (!World || !Goal)
	{
		return 0.f;
	}
	const FVector GoalLocation = Goal->GetAimLocation();
	const FVector FieldDirection = Goal->GetFieldDirection();
	const FVector Axis = Goal->GetMouthAxis();
	const float HalfWidth = Goal->MouthHalfWidth;
	const float Height = Goal->MouthHeight;
	Columns = FMath::Max(1, Columns);
	Rows = FMath::Max(1, Rows);

	const FCollisionObjectQueryParams ObjectParams = ObjectQueryParams(false);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBGoalCoverageGrid), false, IgnoreActor);

	TSet<const AActor*> LargeBlockers;
	TSet<const AActor*> MediumBlockers;
	int32 Blocked = 0;
	for (int32 Column = 0; Column < Columns; ++Column)
	{
		// Columns across the width, rows at the middle of equal bands of the height (never on the floor itself).
		const float U = Columns > 1 ? FMath::Lerp(-1.f, 1.f, static_cast<float>(Column) / (Columns - 1)) : 0.f;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const float V = (Row + 0.5f) / Rows;
			const FVector Start = GoalLocation + Axis * (U * HalfWidth) + FVector::UpVector * (V * Height);
			const FVector End = Start + FieldDirection * TraceLength;
			TArray<FHitResult> Hits;
			World->LineTraceMultiByObjectType(Hits, Start, End, ObjectParams, Params);
			bool bRayBlocked = false;
			FVector BlockPoint = End;
			for (const FHitResult& Hit : Hits)
			{
				AActor* HitActor = Hit.GetActor();
				if (!HitActor || Cast<APawn>(HitActor))
				{
					continue;
				}
				// Only shield objects count: Medium (rank 2) or bigger.
				const int32 Rank = RankOf(HitActor);
				if (Rank >= 2)
				{
					bRayBlocked = true;
					BlockPoint = Hit.ImpactPoint;
					(Rank >= 3 ? LargeBlockers : MediumBlockers).Add(HitActor);
					break;
				}
			}
			Blocked += bRayBlocked ? 1 : 0;
			if (OutRays)
			{
				OutRays->Add({ Start, BlockPoint, bRayBlocked });
			}
		}
	}
	OutLargeBlockers = LargeBlockers.Num();
	OutMediumBlockers = MediumBlockers.Num();
	return static_cast<float>(Blocked) / (Columns * Rows);
}

int32 UWB_FieldAIMeasureLibrary::CountBlockedShotLines(const UObject* WorldContextObject, FVector From, const UWB_TeamGoalComponent* Goal, int32 LineCount,
	int32 MinBlockRank, const APawn* Shooter, TArray<FWB_AIRay>& OutLines)
{
	OutLines.Reset();
	const UWorld* World = WorldOf(WorldContextObject);
	if (!World || !Goal)
	{
		return 0;
	}
	LineCount = FMath::Max(1, LineCount);
	const FVector Axis = Goal->GetMouthAxis();
	// Lines aimed at the middle of the mouth height, from the ball height.
	const FVector MouthCenter = Goal->GetAimLocation() + FVector::UpVector * (Goal->MouthHeight * 0.5f);
	const FCollisionObjectQueryParams ObjectParams = ObjectQueryParams(true);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBShotLines), false, Shooter);
	const int32 ShooterTeam = UWB_TeamLibrary::GetTeamOf(Shooter);

	int32 Blocked = 0;
	for (int32 Line = 0; Line < LineCount; ++Line)
	{
		const float U = LineCount > 1 ? FMath::Lerp(-1.f, 1.f, static_cast<float>(Line) / (LineCount - 1)) : 0.f;
		const FVector End = MouthCenter + Axis * (U * Goal->MouthHalfWidth);
		TArray<FHitResult> Hits;
		World->LineTraceMultiByObjectType(Hits, From, End, ObjectParams, Params);
		bool bLineBlocked = false;
		FVector BlockPoint = End;
		for (const FHitResult& Hit : Hits)
		{
			AActor* HitActor = Hit.GetActor();
			if (!HitActor)
			{
				continue;
			}
			if (const APawn* HitPawn = Cast<APawn>(HitActor))
			{
				// The goalkeeper and the enemies block; a teammate does not.
				const int32 HitTeam = UWB_TeamLibrary::GetTeamOf(HitPawn);
				if (HitTeam < 0 || HitTeam == ShooterTeam)
				{
					continue;
				}
			}
			else if (GetActorSizeRank(HitActor) < MinBlockRank)
			{
				continue;
			}
			bLineBlocked = true;
			BlockPoint = Hit.ImpactPoint;
			break;
		}
		Blocked += bLineBlocked ? 1 : 0;
		OutLines.Add({ From, BlockPoint, bLineBlocked });
	}
	return Blocked;
}

float UWB_FieldAIMeasureLibrary::MeasureWallAheadRatio(const UObject* WorldContextObject, FVector Origin, FVector Direction, float FullAngle, float Range, int32 RayCount,
	const AActor* IgnoreActor, TArray<FWB_AIRay>& OutRays)
{
	OutRays.Reset();
	const UWorld* World = WorldOf(WorldContextObject);
	const FVector Forward = Direction.GetSafeNormal2D();
	if (!World || Forward.IsNearlyZero() || Range <= 0.f)
	{
		return 0.f;
	}
	RayCount = FMath::Max(1, RayCount);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBWallFan), false, IgnoreActor);
	int32 Blocked = 0;
	for (int32 Ray = 0; Ray < RayCount; ++Ray)
	{
		const float Alpha = RayCount > 1 ? static_cast<float>(Ray) / (RayCount - 1) : 0.5f;
		const float Yaw = FMath::Lerp(-FullAngle * 0.5f, FullAngle * 0.5f, Alpha);
		const FVector End = Origin + Forward.RotateAngleAxis(Yaw, FVector::UpVector) * Range;
		// First static obstacle of the ray: pawns, physics objects and floors are skipped (same rule as the breach of the old brain).
		FCollisionQueryParams RayParams = Params;
		bool bRayBlocked = false;
		FVector BlockPoint = End;
		for (int32 Step = 0; Step < 8; ++Step)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, Origin, End, ECC_Pawn, RayParams))
			{
				break;
			}
			AActor* HitActor = Hit.GetActor();
			const UPrimitiveComponent* HitComponent = Hit.GetComponent();
			if (Cast<APawn>(HitActor) || (HitComponent && HitComponent->IsSimulatingPhysics()) || Hit.ImpactNormal.Z > 0.7f)
			{
				RayParams.AddIgnoredActor(HitActor);
				continue;
			}
			bRayBlocked = IsBreakableWall(HitActor);
			BlockPoint = Hit.ImpactPoint;
			break;
		}
		Blocked += bRayBlocked ? 1 : 0;
		OutRays.Add({ Origin, BlockPoint, bRayBlocked });
	}
	return static_cast<float>(Blocked) / RayCount;
}

AActor* UWB_FieldAIMeasureLibrary::FindWallAhead(const UObject* WorldContextObject, const FVector& Origin, const FVector& Direction, float FullAngle, float Range,
	int32 RayCount, const AActor* IgnoreActor)
{
	const UWorld* World = WorldOf(WorldContextObject);
	const FVector Forward = Direction.GetSafeNormal2D();
	if (!World || Forward.IsNearlyZero() || Range <= 0.f)
	{
		return nullptr;
	}
	RayCount = FMath::Max(1, RayCount);
	// Same rays as MeasureWallAheadRatio; the breakable wall hit by most rays wins.
	TMap<AActor*, int32> Counts;
	for (int32 Ray = 0; Ray < RayCount; ++Ray)
	{
		const float Alpha = RayCount > 1 ? static_cast<float>(Ray) / (RayCount - 1) : 0.5f;
		const float Yaw = FMath::Lerp(-FullAngle * 0.5f, FullAngle * 0.5f, Alpha);
		const FVector End = Origin + Forward.RotateAngleAxis(Yaw, FVector::UpVector) * Range;
		FCollisionQueryParams RayParams(SCENE_QUERY_STAT(WBWallAhead), false, IgnoreActor);
		for (int32 Step = 0; Step < 8; ++Step)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, Origin, End, ECC_Pawn, RayParams))
			{
				break;
			}
			AActor* HitActor = Hit.GetActor();
			const UPrimitiveComponent* HitComponent = Hit.GetComponent();
			if (Cast<APawn>(HitActor) || (HitComponent && HitComponent->IsSimulatingPhysics()) || Hit.ImpactNormal.Z > 0.7f)
			{
				RayParams.AddIgnoredActor(HitActor);
				continue;
			}
			if (HitActor && IsBreakableWall(HitActor))
			{
				Counts.FindOrAdd(HitActor)++;
			}
			break;
		}
	}
	AActor* Best = nullptr;
	int32 BestCount = 0;
	for (const TPair<AActor*, int32>& Pair : Counts)
	{
		if (Pair.Value > BestCount)
		{
			Best = Pair.Key;
			BestCount = Pair.Value;
		}
	}
	return Best;
}

AActor* UWB_FieldAIMeasureLibrary::FindPassLineObject(const UObject* WorldContextObject, const FVector& From, const FVector& To, int32 MinRank, int32 MaxRank,
	const TArray<AActor*>& IgnoreActors, float& OutDistanceToEnd)
{
	OutDistanceToEnd = TNumericLimits<float>::Max();
	const UWorld* World = WorldOf(WorldContextObject);
	if (!World)
	{
		return nullptr;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBPassLineObject), false);
	Params.AddIgnoredActors(IgnoreActors);
	TArray<FHitResult> Hits;
	World->LineTraceMultiByObjectType(Hits, From, To, ObjectQueryParams(false), Params);
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		const int32 Rank = HitActor && !Cast<APawn>(HitActor) ? GetActorSizeRank(HitActor) : -1;
		if (Rank >= MinRank && Rank <= MaxRank)
		{
			OutDistanceToEnd = static_cast<float>(FVector::Dist2D(Hit.ImpactPoint, To));
			return HitActor;
		}
	}
	return nullptr;
}

bool UWB_FieldAIMeasureLibrary::IsBreakableWall(const AActor* Actor)
{
	if (!Actor)
	{
		return false;
	}
	if (const UWB_HingedDoorComponent* Door = Actor->FindComponentByClass<UWB_HingedDoorComponent>())
	{
		return Door->IsLocked();
	}
	return Actor->FindComponentByClass<UGeometryCollectionComponent>() != nullptr;
}

bool UWB_FieldAIMeasureLibrary::MeasureCarrierPressure(const APawn* Carrier, const TArray<APawn*>& Enemies, FVector Forward, float FrontDistance, float BackDistance,
	bool& bOutFromBehind, APawn*& OutPresser)
{
	bOutFromBehind = false;
	OutPresser = nullptr;
	if (!Carrier)
	{
		return false;
	}
	const FVector Location = Carrier->GetActorLocation();
	const FVector Ahead = Forward.GetSafeNormal2D();
	double Best = TNumericLimits<double>::Max();
	for (APawn* Enemy : Enemies)
	{
		if (!Enemy)
		{
			continue;
		}
		const FVector ToEnemy = (Enemy->GetActorLocation() - Location) * FVector(1.f, 1.f, 0.f);
		const double Distance = ToEnemy.Size();
		const bool bInFront = Ahead.IsNearlyZero() || FVector::DotProduct(ToEnemy, Ahead) >= 0.0;
		const double Limit = bInFront ? FrontDistance : BackDistance;
		if (Distance <= Limit && Distance < Best)
		{
			Best = Distance;
			OutPresser = Enemy;
			bOutFromBehind = !bInFront;
		}
	}
	return OutPresser != nullptr;
}

bool UWB_FieldAIMeasureLibrary::IsPassLineClear(const UObject* WorldContextObject, FVector From, FVector To, int32 MinBlockRank, const TArray<AActor*>& IgnoreActors)
{
	const UWorld* World = WorldOf(WorldContextObject);
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBPassLine), false);
	Params.AddIgnoredActors(IgnoreActors);
	TArray<FHitResult> Hits;
	World->LineTraceMultiByObjectType(Hits, From, To, ObjectQueryParams(false), Params);
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && !Cast<APawn>(HitActor) && GetActorSizeRank(HitActor) >= MinBlockRank)
		{
			return false;
		}
	}
	return true;
}

bool UWB_FieldAIMeasureLibrary::IsThrowLineClear(const UObject* WorldContextObject, FVector From, FVector To, int32 MinBlockRank, const TArray<AActor*>& IgnoreActors)
{
	const UWorld* World = WorldOf(WorldContextObject);
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBThrowLine), false);
	Params.AddIgnoredActors(IgnoreActors);
	FCollisionObjectQueryParams ObjectParams = ObjectQueryParams(false);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	TArray<FHitResult> Hits;
	World->LineTraceMultiByObjectType(Hits, From, To, ObjectParams, Params);
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || Cast<APawn>(HitActor))
		{
			continue;
		}
		// Without a size (-1): a wall or a surface of the level, it blocks when it stops the players (trigger volumes and zones do not).
		// A movable object blocks from MinBlockRank.
		const int32 Rank = GetActorSizeRank(HitActor);
		const UPrimitiveComponent* Component = Hit.GetComponent();
		const bool bSolid = Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
		if ((Rank < 0 && bSolid) || Rank >= MinBlockRank)
		{
			return false;
		}
	}
	return true;
}

APawn* UWB_FieldAIMeasureLibrary::FindAvailablePassTarget(const APawn* Carrier, const TArray<APawn*>& Allies, const TArray<APawn*>& Enemies, float EnemyClearance,
	int32 MinBlockRank, FVector ForwardGoalLocation)
{
	if (!Carrier)
	{
		return nullptr;
	}
	const FVector From = Carrier->GetActorLocation();
	const double CarrierToGoal = FVector::Dist2D(From, ForwardGoalLocation);
	APawn* BestAhead = nullptr;
	APawn* BestAny = nullptr;
	double BestAheadDistance = TNumericLimits<double>::Max();
	double BestAnyDistance = TNumericLimits<double>::Max();
	TArray<AActor*> Ignore;
	Ignore.Add(const_cast<APawn*>(Carrier));
	for (APawn* Ally : Allies)
	{
		if (!Ally || Ally == Carrier)
		{
			continue;
		}
		float EnemyDistance = 0.f;
		FindNearestPawn(Ally->GetActorLocation(), Enemies, EnemyDistance);
		if (EnemyDistance < EnemyClearance)
		{
			continue;
		}
		Ignore.Add(Ally);
		const bool bClear = IsPassLineClear(Carrier, From, Ally->GetActorLocation(), MinBlockRank, Ignore);
		Ignore.Pop();
		if (!bClear)
		{
			continue;
		}
		const double Distance = FVector::Dist2D(From, Ally->GetActorLocation());
		if (Distance < BestAnyDistance)
		{
			BestAnyDistance = Distance;
			BestAny = Ally;
		}
		if (FVector::Dist2D(Ally->GetActorLocation(), ForwardGoalLocation) < CarrierToGoal && Distance < BestAheadDistance)
		{
			BestAheadDistance = Distance;
			BestAhead = Ally;
		}
	}
	return BestAhead ? BestAhead : BestAny;
}

APawn* UWB_FieldAIMeasureLibrary::FindNearestPawn(FVector From, const TArray<APawn*>& Pawns, float& OutDistance)
{
	APawn* Best = nullptr;
	OutDistance = TNumericLimits<float>::Max();
	for (APawn* Pawn : Pawns)
	{
		if (!Pawn)
		{
			continue;
		}
		const float Distance = static_cast<float>(FVector::Dist2D(From, Pawn->GetActorLocation()));
		if (Distance < OutDistance)
		{
			OutDistance = Distance;
			Best = Pawn;
		}
	}
	return Best;
}

AActor* UWB_FieldAIMeasureLibrary::GetHeldObject(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	TInlineComponentArray<UPhysicsHandleComponent*> Handles(Pawn);
	for (const UPhysicsHandleComponent* Handle : Handles)
	{
		const UPrimitiveComponent* Grabbed = Handle ? Handle->GetGrabbedComponent() : nullptr;
		AActor* Owner = Grabbed ? Grabbed->GetOwner() : nullptr;
		if (!Owner)
		{
			continue;
		}
		TArray<AActor*> Balls;
		UWB_BallPossessionSubsystem::GetRegisteredBalls(Pawn, Balls);
		if (!Balls.Contains(Owner))
		{
			return Owner;
		}
	}
	return nullptr;
}

int32 UWB_FieldAIMeasureLibrary::GetActorSizeRank(AActor* Actor)
{
	if (!Actor || UWB_GrabLibrary::IsGrabExcluded(Actor))
	{
		return -1;
	}
	return UWB_GrabLibrary::GetObjectSizeRank(UWB_GrabLibrary::GetObjectSizeTag(Actor));
}

bool UWB_FieldAIMeasureLibrary::GetNavPathLength(const APawn* Pawn, const FVector& Target, float& OutLength, TArray<FVector>* OutPoints)
{
	OutLength = 0.f;
	UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	UNavigationSystemV1* NavSys = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	const ANavigationData* NavData = NavSys ? NavSys->GetNavDataForProps(Pawn->GetNavAgentPropertiesRef()) : nullptr;
	if (!NavData)
	{
		return false;
	}
	FPathFindingQuery Query(Pawn, *NavData, Pawn->GetActorLocation(), Target);
	const FPathFindingResult Result = NavSys->FindPathSync(Query);
	if (!Result.IsSuccessful() || !Result.Path.IsValid() || Result.Path->IsPartial())
	{
		return false;
	}
	const TArray<FNavPathPoint>& Points = Result.Path->GetPathPoints();
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		OutLength += static_cast<float>(FVector::Dist2D(Points[Index - 1].Location, Points[Index].Location));
	}
	if (OutPoints)
	{
		for (const FNavPathPoint& Point : Points)
		{
			OutPoints->Add(Point.Location);
		}
	}
	return true;
}

bool UWB_FieldAIMeasureLibrary::ComparePathWithWall(const APawn* Pawn, const FVector& Target, float ShortcutRatio, float MaxWallHealth,
	TFunctionRef<bool(const AActor*)> IsUnbreakable, AActor*& OutWall, float& OutPathLength, float& OutWallWayLength, TArray<FWB_AIRay>* OutRays)
{
	OutWall = nullptr;
	OutPathLength = 0.f;
	OutWallWayLength = 0.f;
	UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}
	// The wall must be seen: the first static obstacle of the straight line (line of sight).
	const FVector Start = Pawn->GetActorLocation();
	const FVector End(Target.X, Target.Y, Start.Z);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WBPathVsWall), false, Pawn);
	AActor* Wall = nullptr;
	FVector WallPoint = End;
	for (int32 Step = 0; Step < 8; ++Step)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Pawn, Params))
		{
			break;
		}
		AActor* HitActor = Hit.GetActor();
		const UPrimitiveComponent* HitComponent = Hit.GetComponent();
		if (Cast<APawn>(HitActor) || (HitComponent && HitComponent->IsSimulatingPhysics()) || Hit.ImpactNormal.Z > 0.7f)
		{
			Params.AddIgnoredActor(HitActor);
			continue;
		}
		Wall = HitActor;
		WallPoint = Hit.ImpactPoint;
		break;
	}
	if (!Wall || !IsBreakableWall(Wall) || IsUnbreakable(Wall))
	{
		return false;
	}
	// Only a wall that already lost health, and that a charged Dash breaks.
	float Current = 0.f;
	float Max = 0.f;
	if (!UWB_DestructibleLibrary::GetDestructibleHealth(Wall, Current, Max) || Current >= Max || Current > MaxWallHealth)
	{
		return false;
	}
	OutWall = Wall;
	OutWallWayLength = static_cast<float>(FVector::Dist2D(Start, Target));
	TArray<FVector> PathPoints;
	const bool bHasPath = GetNavPathLength(Pawn, Target, OutPathLength, OutRays ? &PathPoints : nullptr);
	if (OutRays)
	{
		auto AddRay = [OutRays](const FVector& From, const FVector& To, bool bBlocked)
		{
			FWB_AIRay& Ray = OutRays->AddDefaulted_GetRef();
			Ray.Start = From;
			Ray.End = To;
			Ray.bBlocked = bBlocked;
		};
		for (int32 Index = 1; Index < PathPoints.Num(); ++Index)
		{
			AddRay(PathPoints[Index - 1], PathPoints[Index], false);
		}
		AddRay(Start, WallPoint, true);
		AddRay(WallPoint, End, true);
	}
	if (!bHasPath)
	{
		// No complete path: the wall is the only way.
		return true;
	}
	return OutWallWayLength <= OutPathLength * (1.f - ShortcutRatio);
}

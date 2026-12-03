#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WB_FieldAIMeasureLibrary.generated.h"

class UWB_TeamGoalComponent;

/** One ray of a measure, for the 3D display of the debug tools (only filled on demand). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_AIRay
{
	GENERATED_BODY()

	/** Start of the ray. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldAI")
	FVector Start = FVector::ZeroVector;

	/** End of the ray (its full length, or the blocking point). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldAI")
	FVector End = FVector::ZeroVector;

	/** True when something counted by the measure stops the ray. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldAI")
	bool bBlocked = false;
};

/**
 * Shared measures of the field player AI (devis IA champ, lot 3), also used by the goalkeeper (ray grid of the shield) and the debug tools.
 * Pure functions of the world: the team coordinator calls them through the debug switches (UWB_AIDebugSubsystem::GatedMeasure).
 * Every threshold comes from the caller (AI profile): nothing to tune here.
 */
UCLASS()
class WRECKINGBALL_API UWB_FieldAIMeasureLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Ray grid of a goal (devis gardien): Columns x Rows rays across the goal mouth (MouthHalfWidth x MouthHeight), TraceLength cm toward the field.
	 * Only objects of size Medium or bigger block a ray. Returns the blocked share (0..1).
	 * @param OutLargeBlockers Number of distinct Large+ objects that block. @param OutMediumBlockers Same for Medium objects.
	 */
	UFUNCTION(BlueprintCallable, Category = "FieldAI|Measures", meta = (WorldContext = "WorldContextObject"))
	static float MeasureGoalCoverage(const UObject* WorldContextObject, const UWB_TeamGoalComponent* Goal, int32 Columns, int32 Rows, float TraceLength,
		AActor* IgnoreActor, TArray<FWB_AIRay>& OutRays, int32& OutLargeBlockers, int32& OutMediumBlockers);

	/** C++ version of MeasureGoalCoverage with a size rank source (the goalkeeper keeps a cache) and optional rays. */
	static float MeasureGoalCoverageWithRanks(const UWorld* World, const UWB_TeamGoalComponent* Goal, int32 Columns, int32 Rows, float TraceLength, const AActor* IgnoreActor,
		TFunctionRef<int32(AActor*)> RankOf, TArray<FWB_AIRay>* OutRays, int32& OutLargeBlockers, int32& OutMediumBlockers);

	/**
	 * Shot lines (devis IA champ): LineCount lines from From to the goal mouth, spread across MouthHalfWidth. A line is blocked by a pawn of another team than Shooter
	 * (goalkeeper included) or by an object of MinBlockRank or bigger. Returns the number of blocked lines.
	 */
	UFUNCTION(BlueprintCallable, Category = "FieldAI|Measures", meta = (WorldContext = "WorldContextObject"))
	static int32 CountBlockedShotLines(const UObject* WorldContextObject, FVector From, const UWB_TeamGoalComponent* Goal, int32 LineCount, int32 MinBlockRank,
		const APawn* Shooter, TArray<FWB_AIRay>& OutLines);

	/**
	 * Wall ahead fan: RayCount rays over FullAngle around Direction, Range cm long, at Origin height. Returns the share (0..1) of rays stopped first
	 * by a breakable wall (IsBreakableWall). Pawns, physics objects and floors do not stop the rays.
	 */
	UFUNCTION(BlueprintCallable, Category = "FieldAI|Measures", meta = (WorldContext = "WorldContextObject"))
	static float MeasureWallAheadRatio(const UObject* WorldContextObject, FVector Origin, FVector Direction, float FullAngle, float Range, int32 RayCount,
		const AActor* IgnoreActor, TArray<FWB_AIRay>& OutRays);

	/**
	 * Wall ahead (carrier kick into the wall): the breakable wall (IsBreakableWall) met first by the rays of the wall fan, the one hit by most rays.
	 * None when no ray meets a breakable wall.
	 */
	static AActor* FindWallAhead(const UObject* WorldContextObject, const FVector& Origin, const FVector& Direction, float FullAngle, float Range, int32 RayCount,
		const AActor* IgnoreActor);

	/**
	 * P3: first object of size rank MinRank to MaxRank on the straight line From - To (pawns ignored). OutDistanceToEnd: its distance (2D) to To.
	 * None when the line has no such object.
	 */
	static AActor* FindPassLineObject(const UObject* WorldContextObject, const FVector& From, const FVector& To, int32 MinRank, int32 MaxRank,
		const TArray<AActor*>& IgnoreActors, float& OutDistanceToEnd);

	/** True when Actor can be broken by the bots: a Geometry Collection (destructible wall) or a locked door. */
	UFUNCTION(BlueprintPure, Category = "FieldAI|Measures")
	static bool IsBreakableWall(const AActor* Actor);

	/**
	 * Pressure on a carrier: an enemy in its way (in front, along Forward) within FrontDistance, or behind it within BackDistance.
	 * @param bOutFromBehind True when the nearest pressing enemy is behind. @param OutPresser The nearest pressing enemy.
	 */
	UFUNCTION(BlueprintCallable, Category = "FieldAI|Measures")
	static bool MeasureCarrierPressure(const APawn* Carrier, const TArray<APawn*>& Enemies, FVector Forward, float FrontDistance, float BackDistance,
		bool& bOutFromBehind, APawn*& OutPresser);

	/** True when no object of MinBlockRank or bigger stands on the straight line From - To (pawns are ignored). */
	UFUNCTION(BlueprintCallable, Category = "FieldAI|Measures", meta = (WorldContext = "WorldContextObject"))
	static bool IsPassLineClear(const UObject* WorldContextObject, FVector From, FVector To, int32 MinBlockRank, const TArray<AActor*>& IgnoreActors);

	/**
	 * Throw line From - To: blocked by a wall or any other non-movable surface, and by an object of MinBlockRank or bigger. Pawns never block it
	 * (the target is one). IgnoreActors: the thrower and its held object.
	 */
	UFUNCTION(BlueprintCallable, Category = "FieldAI|Measures", meta = (WorldContext = "WorldContextObject"))
	static bool IsThrowLineClear(const UObject* WorldContextObject, FVector From, FVector To, int32 MinBlockRank, const TArray<AActor*>& IgnoreActors);

	/**
	 * Available ally of a carrier: pass line without object of MinBlockRank or bigger, and no enemy within EnemyClearance of the ally.
	 * The nearest available ally ahead (toward ForwardGoalLocation) first, else the nearest one. None when nobody is available.
	 */
	UFUNCTION(BlueprintCallable, Category = "FieldAI|Measures")
	static APawn* FindAvailablePassTarget(const APawn* Carrier, const TArray<APawn*>& Allies, const TArray<APawn*>& Enemies, float EnemyClearance,
		int32 MinBlockRank, FVector ForwardGoalLocation);

	/** Nearest pawn of Pawns to From (2D). None when Pawns is empty; OutDistance is then very large. */
	UFUNCTION(BlueprintPure, Category = "FieldAI|Measures")
	static APawn* FindNearestPawn(FVector From, const TArray<APawn*>& Pawns, float& OutDistance);

	/** Object held by Pawn through its physics handle (the ball excluded). None when it holds nothing. */
	UFUNCTION(BlueprintPure, Category = "FieldAI|Measures")
	static AActor* GetHeldObject(const APawn* Pawn);

	/** Size rank of Actor (UWB_GrabLibrary: Tiny 0, Small 1, Medium 2, Large 3, XLarge 4); -1 for a NoGrab object or without size. */
	UFUNCTION(BlueprintPure, Category = "FieldAI|Measures")
	static int32 GetActorSizeRank(AActor* Actor);

	/**
	 * Path or wall (defense chase): compares the NavMesh path to Target with the straight way through the first wall seen on the line.
	 * The wall counts only when it is breakable, already damaged, not remembered as unbreakable (IsUnbreakable), and its health is at most MaxWallHealth
	 * (a charged Dash breaks it). Returns true when the straight way is at least ShortcutRatio shorter. OutWall: the wall of the straight way.
	 * OutRays (debug layer, optional): the NavMesh path segments (not blocked) and the straight way through the wall (blocked).
	 */
	static bool ComparePathWithWall(const APawn* Pawn, const FVector& Target, float ShortcutRatio, float MaxWallHealth, TFunctionRef<bool(const AActor*)> IsUnbreakable,
		AActor*& OutWall, float& OutPathLength, float& OutWallWayLength, TArray<FWB_AIRay>* OutRays = nullptr);

	/** Length (cm, 2D) of the NavMesh path of Pawn to Target. False when there is no complete path. OutPoints (optional): the points of the path. */
	static bool GetNavPathLength(const APawn* Pawn, const FVector& Target, float& OutLength, TArray<FVector>* OutPoints = nullptr);
};

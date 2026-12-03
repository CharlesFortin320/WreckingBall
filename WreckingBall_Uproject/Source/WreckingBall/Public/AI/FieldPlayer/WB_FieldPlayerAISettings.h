#pragma once

#include "CoreMinimal.h"
#include "WB_FieldPlayerAISettings.generated.h"

class UBehaviorTree;

/**
 * Field player AI of the 4v4 (devis IA champ): every distance, duration, threshold and weight of the design (design-roles-couloirs.md).
 * Section FieldPlayer of UWB_SoccerAIProfile (DA_SoccerAIProfile_Default): one place for all the field AI settings.
 * Distances in cm, times in seconds, ratios from 0 to 1. Weighted draws: weights, never booleans (any scale, they are normalized).
 */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_FieldPlayerAISettings
{
	GENERATED_BODY()

	// ---- Tree and evaluation rhythm ----

	/** Behavior Tree run by the 4v4 field bots (BT_FieldPlayer). Empty: the field AI is off for every bot and a warning is logged (no silent fallback). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Tree")
	TSoftObjectPtr<UBehaviorTree> BehaviorTree;

	/** Light timer of the team coordinator: distances, bands, pressure on the carrier, shot lines near the goal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Tree", meta = (ClampMin = "0.05", Units = "Seconds"))
	float LightTimerInterval = 0.5f;

	/** Slow timer of the team coordinator: goal ray grids, NavMesh path costs, wall fan, band duplicates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Tree", meta = (ClampMin = "0.1", Units = "Seconds"))
	float SlowTimerInterval = 2.5f;

	/** Seconds after the GO during which the kickoff branch stays active when nobody takes the ball (safety). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Tree", meta = (ClampMin = "0", Units = "Seconds"))
	float KickoffMaxDuration = 6.f;

	// ---- Bands ----

	/** Seconds between two checks of two bots in the same band (the bot with the shortest NavMesh path takes the free band). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Bands", meta = (ClampMin = "0.1", Units = "Seconds"))
	float BandDuplicateCheckInterval = 2.f;

	// ---- Offensive tasks ----

	/** Minimum time an offensive task (Scout / Support) is kept before the coordinator may give another one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Seconds"))
	float OffensiveTaskMinHoldTime = 1.5f;

	/** Scout: enemy goal covered at this share or more of the ray grid -> the Scout clears it (P1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", ClampMax = "1"))
	float GoalBlockedThreshold = 0.4f;

	/** Scout clearing the goal: stops once the enemy goal cover is at this share or less. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", ClampMax = "1"))
	float GoalClearedThreshold = 0.1f;

	/** Scout harass: enemy within this distance as throw or Dash target, else the enemy goalkeeper. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float ScoutHarassRange = 1000.f;

	/** Support in the band next to the carrier: forward pass spot at least this far from the carrier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float SupportForwardMinDistance = 500.f;

	/** Support in the band next to the carrier: forward pass spot at most this far from the carrier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float SupportForwardMaxDistance = 1000.f;

	/** Support: helps the carrier (Dash on the enemies around it) when an enemy is closer to the carrier than this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float SupportHelpEnemyDistance = 400.f;

	/** P2: distance kept from every enemy in the enemy zone (sprint). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float KeepDistanceFromEnemy = 400.f;

	/** P3: a Medium object on the pass line within this distance is taken (then thrown, BT_Lancer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float PassLineObjectPickDistance = 300.f;

	/** Scout "go and look at the enemy goal": the goal counts as seen once the Scout is this close to it with a clear line of sight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float ScoutGoalCheckDistance = 1500.f;

	/** Scout clearing the enemy goal: Large / XLarge objects within this distance of the enemy goal mouth are candidates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float GoalClearSearchRadius = 600.f;

	/** Harass (Scout, exhausted chaser, Sentinel without energy): Small / Medium objects within this distance of the bot are candidates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float HarassObjectSearchRadius = 800.f;

	/** P3 + P4 pass spot: number of candidate spots tried along its band in the enemy zone (the best one: clear pass line, fewest blocked shot lines). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "1"))
	int32 PassSpotCandidateCount = 3;

	/** P3 + P4 pass spot: nearest candidate, at this distance from the enemy goal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float PassSpotGoalDistanceMin = 500.f;

	/** P3 + P4 pass spot: farthest candidate, at this distance from the enemy goal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Offensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float PassSpotGoalDistanceMax = 1100.f;

	// ---- Carrier ----

	/** Pressure on the carrier: an enemy in its way (between it and the enemy territory) at this distance or less. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float CarrierPressureFrontDistance = 400.f;

	/** Pressure on the carrier: an enemy behind it at this distance or less. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float CarrierPressureBackDistance = 400.f;

	/** Available ally: no enemy closer to the ally than this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float PassAllyEnemyClearance = 300.f;

	/** Available ally: an object of this size rank or bigger on the pass line blocks it (Tiny 0, Small 1, Medium 2, Large 3, XLarge 4: UWB_GrabLibrary::GetObjectSizeRank). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0"))
	int32 PassLineBlockMinSizeRank = 2;

	/** Enemy closer than this to the carrier: the feint comes before the kick into the wall (no draw). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float FeintBeforeKickDistance = 400.f;

	/** Wall ahead fan: full angle, centered on the walking direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float WallFanAngle = 40.f;

	/** Wall ahead fan: length of the rays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float WallFanRange = 1000.f;

	/** Wall ahead fan: number of rays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "1"))
	int32 WallFanRayCount = 9;

	/** Wall ahead fan: share of rays stopped by destructible walls from which the way is blocked (kick into the wall draw). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", ClampMax = "1"))
	float WallAheadThreshold = 0.6f;

	/** Enemy zone: the carrier gets this close to the enemy goal before it shoots or passes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float FinishApproachDistance = 800.f;

	/** Number of shot lines from the ball to the goal, spread across the goal mouth (MouthHalfWidth). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "1"))
	int32 ShotLineCount = 5;

	/**
	 * ShotChoice table: chance to shoot (0..1) for 0, 1, 2... blocked shot lines (index = blocked lines). The rest is pass (or wait without available ally).
	 * Start values: 1, 0.85, 0.65, 0.40, 0.15, 0.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier")
	TArray<float> ShootChanceByBlockedLines = { 1.f, 0.85f, 0.65f, 0.4f, 0.15f, 0.f };

	/** Carrier advancing toward the enemy territory: walks to a point of its band this far ahead of itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float CarrierAdvanceStep = 600.f;

	/** Carrier pressed from the front: feints once the enemy in front is this close (and the feint is ready). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float FeintTriggerDistance = 300.f;

	/** Carrier waiting in the enemy zone (no shot, no available ally): steps back this far from the approach distance, facing its allies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", Units = "Centimeters"))
	float CarrierWaitBackDistance = 300.f;

	/** Shot of the bot carrier on a free shot line: charge (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Carrier", meta = (ClampMin = "0", ClampMax = "1"))
	float ShotCharge = 1.f;

	// ---- Reception ----

	/** Receiver in the enemy zone at this distance or less from the goal: turns toward the shot during the reception. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Reception", meta = (ClampMin = "0", Units = "Centimeters"))
	float ReceiverShootOrientDistance = 1200.f;

	/** Time to turn toward the shot during the reception. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Reception", meta = (ClampMin = "0", Units = "Seconds"))
	float ReceiverShootOrientTime = 0.25f;

	// ---- Defense ----

	/** Chase: the bot sprints while its target is farther than this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float ChaseSprintDistance = 1200.f;

	/** Chase: target reached at this distance (with sprint). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float ChaseSuccessDistance = 200.f;

	/** Chase with no energy left: target reached at this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float ChaseSuccessDistanceExhausted = 400.f;

	/** Exhausted chaser: time spent looking for a Small / Medium object to throw on its target, before walking again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Seconds"))
	float HarassSearchDuration = 4.f;

	/** Path or wall: the straight way through a seen, damaged wall is taken when it is at least this share shorter than the NavMesh path. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", ClampMax = "1"))
	float WallShortcutRatio = 0.3f;

	/** Path or wall: minimum energy (0..1) to choose the wall. 0: off (design start value). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", ClampMax = "1"))
	float WallShortcutMinEnergy = 0.f;

	/** Sentinel: own goal covered at this share or more = covered (watch the shield), else build or block. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", ClampMax = "1"))
	float OwnGoalCoveredThreshold = 0.4f;

	/** Sentinel: search time of a Large / XLarge object for the shield (separate from the goalkeeper PatrolDuration). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Seconds"))
	float SentinelSearchDuration = 7.f;

	/** Sentinel carrying an object: an enemy carrier this close to the own goal makes it get rid of the object. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float SentinelInterruptDistance = 800.f;

	/** Blocker whose target holds the ball: gets this close, then Dashes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float BlockerPressDistance = 300.f;

	/** Defender without an enemy in its band: stands in its band at this share of the way from the enemy carrier to its own goal (0 = at the carrier, 1 = at the goal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", ClampMax = "1"))
	float NoTargetGoalShare = 0.5f;

	/** Cutting the pass line enemy carrier - its target: stands at this share of the way from the carrier to the target (0 = at the carrier, 1 = at the target). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", ClampMax = "1"))
	float CutPassTargetShare = 0.7f;

	/** Sentinel watching a covered goal: stands this far from its goal, toward the ball. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float SentinelWatchDistance = 400.f;

	/** Shield thief: an enemy that holds a Large / XLarge object within this distance of the own goal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float ShieldThiefGoalDistance = 1000.f;

	/** Dash into a wall (path or wall): the bot Dashes once this close to the wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Defensive", meta = (ClampMin = "0", Units = "Centimeters"))
	float WallDashRange = 300.f;

	// ---- Energy and Dash ----

	/** Attack: Dash allowed from this energy (0..1). In defense the bot Dashes as long as it has energy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Energy", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackDashMinEnergy = 0.4f;

	// ---- Destruction ----

	/** Bots of one team in a destruction task at the same time (Dash or kick into a wall; throws do not count). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Destruction", meta = (ClampMin = "0"))
	int32 DestructionTokensPerTeam = 2;

	/** A wall that resists more than this number of Dashes is remembered as unbreakable by the whole team. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Destruction", meta = (ClampMin = "1"))
	int32 WallMaxDashesBeforeUnbreakable = 3;

	// ---- Situations (lot 4) ----

	/** Free ball: the bot that goes for it sprints while farther than this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Situations", meta = (ClampMin = "0", Units = "Centimeters"))
	float FreeBallSprintDistance = 600.f;

	/**
	 * Ally goalkeeper with the ball, Center bot far from the own goal: the Upper and Lower bots stand this much nearer to the goal than the Center bot
	 * (point of the triangle outward). The passes of the goalkeeper use the Relaunch settings of the profile (Goalkeeper section).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Situations", meta = (ClampMin = "0", Units = "Centimeters"))
	float GoalkeeperTriangleOffset = 500.f;

	/** Spots at the border of the allied zone (triangle far point, falling back at the border): this far inside the zone box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Situations", meta = (ClampMin = "0", Units = "Centimeters"))
	float ZoneBorderMargin = 150.f;

	/** Kickoff Dash: the taker walks around the ball, this far from it, so that its Dash line never crosses the ball. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Situations", meta = (ClampMin = "0", Units = "Centimeters"))
	float KickoffDashBallClearance = 180.f;

	/** Kickoff Dash: the taker Dashes once the opponent in front is within this distance (and the line is clear of the ball). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Situations", meta = (ClampMin = "0", Units = "Centimeters"))
	float KickoffDashRange = 450.f;

	/** Kickoff Dash: without an opening after this time, the taker gives up the Dash and sprints to the ball. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Situations", meta = (ClampMin = "0", Units = "Seconds"))
	float KickoffDashMaxWait = 2.5f;

	// ---- Object in hands, BT_Lancer (lot 5) ----

	/** Throw: a target is valid when it is within this distance of the thrower and the throw line is clear (else the next target of the list). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Throw", meta = (ClampMin = "0", Units = "Centimeters"))
	float ThrowMaxRange = 1500.f;

	/** Throw line: an object of this size rank or bigger blocks it (Tiny 0, Small 1, Medium 2, Large 3, XLarge 4). Walls always block it, players never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Throw", meta = (ClampMin = "0", ClampMax = "4"))
	int32 ThrowLineBlockMinSizeRank = 2;

	/** Attack throw list, target 4: the enemy goalkeeper, only when it is this close to the thrower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Throw", meta = (ClampMin = "0", Units = "Centimeters"))
	float AttackThrowGoalkeeperRange = 1000.f;

	/** Sentinel throw on the carrier path: aims at the point of the carrier-to-own-goal line this far in front of the carrier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Throw", meta = (ClampMin = "0", Units = "Centimeters"))
	float SentinelThrowPathLead = 300.f;

	// ---- Movement rules ----

	/** Longest time a bot keeps one task before it falls back to the next branch (time in pause excluded). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Movement", meta = (ClampMin = "0", Units = "Seconds"))
	float TaskMaxDuration = 8.f;

	/** Clearing a blocked path: throw direction tolerance around the opposite of the destination. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Movement", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float ClearPathThrowTolerance = 45.f;

	/** Blocked path: a moving bot that gains less than PathBlockedMinProgress in this time looks for a physics object in its way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Movement", meta = (ClampMin = "0.1", Units = "Seconds"))
	float PathBlockedTime = 1.f;

	/** Blocked path: least distance gained during PathBlockedTime by a bot that moves freely. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Movement", meta = (ClampMin = "0", Units = "Centimeters"))
	float PathBlockedMinProgress = 50.f;

	/** Blocked path: physics objects (Medium or bigger) this far in front of the bot are candidates to clear (Large, XLarge, then Medium). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Movement", meta = (ClampMin = "0", Units = "Centimeters"))
	float PathBlockProbeDistance = 200.f;

	/** An object search with no result (harass, shield) is not tried again before this time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Movement", meta = (ClampMin = "0", Units = "Seconds"))
	float SearchRetryDelay = 3.f;

	// ---- Weighted draws (weights, any scale) ----

	/** Dash on a player or a wall: weight of the charged Dash (65 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float DashChargedWeight = 65.f;

	/** Dash on a player or a wall: weight of the tap Dash (35 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float DashTapWeight = 35.f;

	/** Throw of a Small / Medium object: weight of the charged throw (75 at start). Large / XLarge objects are always charged. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float ThrowChargedWeight = 75.f;

	/** Throw of a Small / Medium object: weight of the uncharged throw (25 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float ThrowUnchargedWeight = 25.f;

	/** Charged throw: lowest charge (0..1) of the random charge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0", ClampMax = "1"))
	float ThrowChargeMin = 0.75f;

	/** Charged throw: highest charge (0..1) of the random charge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0", ClampMax = "1"))
	float ThrowChargeMax = 1.f;

	/** SentinelWillBuild: weight of building the shield (50 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float SentinelBuildWeight = 50.f;

	/** SentinelWillBuild: weight of guarding its band as a Blocker (50 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float SentinelBlockWeight = 50.f;

	/** Sentinel throw: weight of the carrier-to-goal path as target (75 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float SentinelThrowPathWeight = 75.f;

	/** Sentinel throw: weight of the carrier itself as target (25 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float SentinelThrowCarrierWeight = 25.f;

	/** KickWallChoice: weight of going on (and feinting if needed) (60 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float CarrierAdvanceWeight = 60.f;

	/** KickWallChoice: weight of the charged kick into the wall (40 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float CarrierKickWallWeight = 40.f;

	/** FeintRead (defender facing a carrier that feints): weight of Dashing into the feint anyway (fooled, the Dash misses). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float FeintFooledWeight = 50.f;

	/** FeintRead: weight of reading the feint (the defender waits for its end, then reacts after FeintReactionDelay). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float FeintReadWeight = 50.f;

	/** KickoffChoice: weight of walking to the ball (50 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float KickoffWalkWeight = 50.f;

	/** KickoffChoice: weight of sprinting to the ball (25 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float KickoffSprintWeight = 25.f;

	/** KickoffChoice: weight of the Dash on the opponent in front (25 at start). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Draws", meta = (ClampMin = "0"))
	float KickoffDashWeight = 25.f;

	// ---- Imperfection (all perfect at start) ----

	/** Dash aim error: random yaw offset up to this angle, each side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Imperfection", meta = (ClampMin = "0", Units = "Degrees"))
	float DashAimError = 0.f;

	/** Throw aim error: random yaw offset up to this angle, each side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Imperfection", meta = (ClampMin = "0", Units = "Degrees"))
	float ThrowAimError = 0.f;

	/** Shot aim error: random yaw offset up to this angle, each side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Imperfection", meta = (ClampMin = "0", Units = "Degrees"))
	float ShotAimError = 0.f;

	/** Delay before a bot reacts to a new decision of its coordinator. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Imperfection", meta = (ClampMin = "0", Units = "Seconds"))
	float ReactionDelay = 0.f;

	/** Missed Dash: delay before the bot evaluates its situation again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Imperfection", meta = (ClampMin = "0", Units = "Seconds"))
	float MissedDashReactionDelay = 0.5f;

	/** Defender that read a feint: delay between the end of the feint and its Dash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Imperfection", meta = (ClampMin = "0", Units = "Seconds"))
	float FeintReactionDelay = 0.3f;

	// ---- Debug ----

	/** Decision log of each bot: number of entries kept (ring buffer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldPlayer|Debug", meta = (ClampMin = "1"))
	int32 DecisionLogSize = 64;
};

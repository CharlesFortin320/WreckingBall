#pragma once

#include "CoreMinimal.h"
#include "WB_FieldPlayerTypes.generated.h"

/** Offensive task of a field bot while its team holds the ball (devis IA champ, lot 2). Given by the team coordinator. */
UENUM(BlueprintType)
enum class EWB_OffensiveTask : uint8
{
	/** No offensive task (the team does not hold the ball, or the bot is the carrier). */
	None UMETA(DisplayName = "None"),
	/** The bot nearest to the enemy territory: checks the enemy goal, clears it, harasses. */
	Scout UMETA(DisplayName = "Scout (Eclaireur)"),
	/** The other bots: help the carrier under pressure, offer a forward pass. */
	Support UMETA(DisplayName = "Support")
};

/** Defensive task of a field bot in its allied zone (devis IA champ, lot 2). Given by the team coordinator. */
UENUM(BlueprintType)
enum class EWB_DefensiveTask : uint8
{
	/** No defensive task (the team holds the ball, or the bot is out of its allied zone). */
	None UMETA(DisplayName = "None"),
	/** The bot nearest to its own goal: checks the goal cover, builds the shield, stops the shield thief. */
	Sentinel UMETA(DisplayName = "Sentinel (Sentinelle)"),
	/** The other bots: stand between their target and the zone entry or the carrier, press their target when it holds the ball. */
	Blocker UMETA(DisplayName = "Blocker (Bloqueur)")
};

/** Result of the ShotChoice draw of a bot carrier in the enemy zone (table of the blocked shot lines). */
UENUM(BlueprintType)
enum class EWB_ShotChoice : uint8
{
	/** No draw yet. */
	None UMETA(DisplayName = "None"),
	/** Shoot on a free line. */
	Shoot UMETA(DisplayName = "Shoot (Tir)"),
	/** Pass to the available ally. */
	Pass UMETA(DisplayName = "Pass (Passe)"),
	/** No available ally: step back facing the allies and wait. */
	Wait UMETA(DisplayName = "Wait (Attente)")
};

/** Result of the KickoffChoice draw of the kickoff taker, at the GO. */
UENUM(BlueprintType)
enum class EWB_KickoffChoice : uint8
{
	/** No draw yet. */
	None UMETA(DisplayName = "None"),
	/** Walk to the ball. */
	Walk UMETA(DisplayName = "Walk (Marcher)"),
	/** Sprint to the ball. */
	Sprint UMETA(DisplayName = "Sprint (Sprinter)"),
	/** Dash on the opponent in front. */
	Dash UMETA(DisplayName = "Dash (Dasher)")
};

/** Why the bot holds an object: written by the branch that made it grab, read by BT_Lancer to pick the throw target. */
UENUM(BlueprintType)
enum class EWB_ThrowContext : uint8
{
	/** Not set: BT_Lancer uses the team situation (attack target list, else the default defense target). */
	None UMETA(DisplayName = "None"),
	/** Clearing a path blocked by physics objects: throw opposite to the destination. */
	ClearPath UMETA(DisplayName = "Clear Path (DegagerChemin)"),
	/** Sentinel: charged throw on the carrier path to the goal, or on the carrier. */
	Sentinel UMETA(DisplayName = "Sentinel (Sentinelle)"),
	/** Exhausted chaser: throw on its target. */
	DefenseHarass UMETA(DisplayName = "Defense Harass (HarcelementDefense)"),
	/** Scout: throw on an enemy within range, else the enemy goalkeeper. */
	ScoutHarass UMETA(DisplayName = "Scout Harass (HarcelementEclaireur)")
};

/** Names of the Blackboard keys of BB_FieldPlayer (51 keys of the Behavior Tree whiteboard). The coordinator and the BT nodes use only these. */
namespace WBFieldKeys
{
	inline const FName MyBand(TEXT("MyBand"));
	inline const FName TeamHasBall(TEXT("TeamHasBall"));
	inline const FName CarrierZone(TEXT("CarrierZone"));
	inline const FName OffensiveTask(TEXT("OffensiveTask"));
	inline const FName Carrier(TEXT("Carrier"));
	inline const FName CarrierUnderPressure(TEXT("CarrierUnderPressure"));
	inline const FName EnemyGoalCoverage(TEXT("EnemyGoalCoverage"));
	inline const FName EnemyGoalSeen(TEXT("EnemyGoalSeen"));
	inline const FName HeldObject(TEXT("HeldObject"));
	inline const FName NearestEnemy(TEXT("NearestEnemy"));
	inline const FName Energy(TEXT("Energy"));
	inline const FName CommittedAction(TEXT("CommittedAction"));
	inline const FName TargetLocation(TEXT("TargetLocation"));
	inline const FName PassLineObject(TEXT("PassLineObject"));
	inline const FName NearestEnemyDist(TEXT("NearestEnemyDist"));
	inline const FName ThrowTarget(TEXT("ThrowTarget"));
	inline const FName DashTarget(TEXT("DashTarget"));
	inline const FName MyZone(TEXT("MyZone"));
	inline const FName TargetZone(TEXT("TargetZone"));
	inline const FName ChaseTarget(TEXT("ChaseTarget"));
	inline const FName TargetDist(TEXT("TargetDist"));
	inline const FName TargetHasBall(TEXT("TargetHasBall"));
	inline const FName DefensiveTask(TEXT("DefensiveTask"));
	inline const FName OwnGoalCoverage(TEXT("OwnGoalCoverage"));
	inline const FName ShieldThief(TEXT("ShieldThief"));
	inline const FName SentinelWillBuild(TEXT("SentinelWillBuild"));
	inline const FName GoalkeeperBuilding(TEXT("GoalkeeperBuilding"));
	inline const FName CarrierToOwnGoalDist(TEXT("CarrierToOwnGoalDist"));
	inline const FName WallToBreak(TEXT("WallToBreak"));
	inline const FName InOwnBand(TEXT("InOwnBand"));
	inline const FName IsCarrier(TEXT("IsCarrier"));
	inline const FName PressureFromBehind(TEXT("PressureFromBehind"));
	inline const FName PassTarget(TEXT("PassTarget"));
	inline const FName WallAheadRatio(TEXT("WallAheadRatio"));
	inline const FName KickWallChoice(TEXT("KickWallChoice"));
	inline const FName GoalDist(TEXT("GoalDist"));
	inline const FName BlockedShotLines(TEXT("BlockedShotLines"));
	inline const FName ShotChoice(TEXT("ShotChoice"));
	inline const FName IsPassReceiver(TEXT("IsPassReceiver"));
	inline const FName PassMode(TEXT("PassMode"));
	inline const FName PassReceivePoint(TEXT("PassReceivePoint"));
	inline const FName KickoffActive(TEXT("KickoffActive"));
	inline const FName IsKickoffTaker(TEXT("IsKickoffTaker"));
	inline const FName KickoffChoice(TEXT("KickoffChoice"));
	inline const FName BallIsFree(TEXT("BallIsFree"));
	inline const FName IsNearestToBall(TEXT("IsNearestToBall"));
	inline const FName BallLocation(TEXT("BallLocation"));
	inline const FName GoalkeeperCarrier(TEXT("GoalkeeperCarrier"));
	inline const FName GKCarrierIsAlly(TEXT("GKCarrierIsAlly"));
	inline const FName IsPresser(TEXT("IsPresser"));
	inline const FName ThrowContext(TEXT("ThrowContext"));
	inline const FName ThrowPoint(TEXT("ThrowPoint"));
}

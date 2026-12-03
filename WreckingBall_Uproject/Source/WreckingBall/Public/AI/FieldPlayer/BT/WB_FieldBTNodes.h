#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "AI/FieldPlayer/WB_FieldPlayerTypes.h"
#include "WB_FieldBTNodes.generated.h"

class AWB_SoccerAIController_Base;

/**
 * Service "Coordinator" of the root of BT_FieldPlayer (whiteboard): links the bot to its team coordinator, which writes the Blackboard keys
 * on events and on its light and slow timers. No tick: the service only asks a first evaluation when the tree starts.
 */
UCLASS(meta = (DisplayName = "WB Coordinator Link"))
class WRECKINGBALL_API UBTService_WBCoordinatorLink : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_WBCoordinatorLink();

protected:
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;
};

/** Memory of the field tasks: time spent (pause excluded), phase, a value of the task. */
struct FWB_FieldTaskMemory
{
	float Elapsed = 0.f;
	int32 Phase = 0;
	float Value = 0.f;
	bool bHasToken = false;
};

/**
 * Base of the tasks of the field AI: reports the active task to the debug (decision snapshot, log, step) and fails a task that lasts more than
 * TaskMaxDuration (lot 9, time in pause excluded). Children implement StartFieldTask and TickFieldTask.
 */
UCLASS(Abstract)
class WRECKINGBALL_API UBTTask_WBBase : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_WBBase();

	/** Name of the task in English, shown in the active chain of the debug tools (e.g. "Go to the ball"). Empty: the node name. */
	UPROPERTY(EditAnywhere, Category = "Field Task")
	FString TaskLabel;

	/** True: the task may run without end (holding a spot); TaskMaxDuration does not apply. */
	UPROPERTY(EditAnywhere, Category = "Field Task")
	bool bNoMaxDuration = false;

	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FWB_FieldTaskMemory); }

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override final;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override final;
	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	/** Starts the task. InProgress keeps it ticking. */
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) { return EBTNodeResult::Succeeded; }

	/** Ticks the task while InProgress. Return InProgress to go on. */
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) { return EBTNodeResult::Succeeded; }

	/** End of the task (success, failure or abort): stop moving, give back a token, clear CommittedAction. */
	virtual void EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory);

	/** Location of an actor or vector key. False when the key is not set. */
	static bool GetKeyLocation(const UBehaviorTreeComponent& OwnerComp, const FBlackboardKeySelector& Key, FVector& OutLocation);

	/** Sets the CommittedAction key of the bot (throw or Dash in progress). */
	static void SetCommitted(UBehaviorTreeComponent& OwnerComp, bool bCommitted);
};

/** Speed of a field move. */
UENUM()
enum class EWB_AIMoveSpeed : uint8
{
	/** Walks. */
	Walk UMETA(DisplayName = "Walk"),
	/** Sprints (when the energy allows it). */
	Sprint UMETA(DisplayName = "Sprint"),
	/** Sprints while farther than SprintDistanceSetting, then walks. */
	SprintIfFar UMETA(DisplayName = "Sprint if far")
};

/** Moves the bot toward a location or an actor (NavMesh), walking or sprinting. Succeeds on arrival, or holds the spot facing the ball (bHoldOnArrival). */
UCLASS(meta = (DisplayName = "WB Move To"))
class WRECKINGBALL_API UBTTask_WBMoveTo : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBMoveTo();

	/** Destination: a Vector or an Actor key. */
	UPROPERTY(EditAnywhere, Category = "Move")
	FBlackboardKeySelector TargetKey;

	/** Walk, sprint, or sprint while far. */
	UPROPERTY(EditAnywhere, Category = "Move")
	EWB_AIMoveSpeed Speed = EWB_AIMoveSpeed::Walk;

	/** SprintIfFar: name of the distance setting of the FieldPlayer profile (e.g. ChaseSprintDistance). */
	UPROPERTY(EditAnywhere, Category = "Move")
	FName SprintDistanceSetting;

	/** Arrival distance: name of a setting of the FieldPlayer profile. Empty: the AcceptanceRadius of the profile. */
	UPROPERTY(EditAnywhere, Category = "Move")
	FName AcceptanceSetting;

	/** True: on arrival the bot holds the spot (and follows the key if it moves), facing the ball, until the tree aborts the task. */
	UPROPERTY(EditAnywhere, Category = "Move")
	bool bHoldOnArrival = false;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;
};

/** Stands still and faces the ball until the tree aborts the task (observation, waiting in its band). */
UCLASS(meta = (DisplayName = "WB Hold"))
class WRECKINGBALL_API UBTTask_WBHold : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBHold();

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

/** Placeholder of a task of a later lot (skeleton of the tree): writes "not built yet" to the log and holds like WB Hold. */
UCLASS(meta = (DisplayName = "WB Placeholder"))
class WRECKINGBALL_API UBTTask_WBPlaceholder : public UBTTask_WBHold
{
	GENERATED_BODY()

public:
	UBTTask_WBPlaceholder();

	/** Lot of the devis that builds this task (e.g. "Lot 8"). */
	UPROPERTY(EditAnywhere, Category = "Field Task")
	FString PlannedLot;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual FString GetStaticDescription() const override;
};

/** Dash on an actor (player or wall): draw charged / tap (AI.Draw.DashCharge), aim error, destruction token for a wall. Succeeds when the Dash ends. */
UCLASS(meta = (DisplayName = "WB Dash At"))
class WRECKINGBALL_API UBTTask_WBDashAt : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBDashAt();

	/** Target of the Dash: an Actor key (DashTarget, WallToBreak...). */
	UPROPERTY(EditAnywhere, Category = "Dash")
	FBlackboardKeySelector TargetKey;

	/** True: the target is a wall: needs a destruction token, and a Dash that does not break it counts for the unbreakable memory. */
	UPROPERTY(EditAnywhere, Category = "Dash")
	bool bWallDash = false;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
	virtual void EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory) override;
};

/** Goes to an object and grabs it; writes HeldObject and ThrowContext (why it holds it, read by BT_Lancer). */
UCLASS(meta = (DisplayName = "WB Grab"))
class WRECKINGBALL_API UBTTask_WBGrab : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBGrab();

	/** Object to grab: an Actor key. */
	UPROPERTY(EditAnywhere, Category = "Grab")
	FBlackboardKeySelector TargetKey;

	/** Why the bot takes it: written to the ThrowContext key once it holds it. */
	UPROPERTY(EditAnywhere, Category = "Grab")
	EWB_ThrowContext ThrowContext = EWB_ThrowContext::None;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

/** Charge of a kick or a throw. */
UENUM()
enum class EWB_AIKickCharge : uint8
{
	/** Charge read from a setting of the FieldPlayer profile (ChargeSetting). */
	Setting UMETA(DisplayName = "From a setting"),
	/** Throw: draw charged / uncharged (AI.Draw.ThrowCharge) for Small / Medium, always charged for Large / XLarge. Charged: random ThrowChargeMin to ThrowChargeMax. */
	ThrowDraw UMETA(DisplayName = "Throw draw"),
	/** Always charged: random ThrowChargeMin to ThrowChargeMax. */
	Charged UMETA(DisplayName = "Charged"),
	/** Drop: release at once (throw without charge). */
	Drop UMETA(DisplayName = "Drop")
};

/** Turns toward a target, presses the kick (shot, kick into a wall, throw of the held object), releases it at the wanted charge. Succeeds when the action ends. */
UCLASS(meta = (DisplayName = "WB Charged Kick"))
class WRECKINGBALL_API UBTTask_WBChargedKick : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBChargedKick();

	/** Target: an Actor or Vector key. Not set: straight ahead (drop). */
	UPROPERTY(EditAnywhere, Category = "Kick")
	FBlackboardKeySelector TargetKey;

	/** How the charge is chosen. */
	UPROPERTY(EditAnywhere, Category = "Kick")
	EWB_AIKickCharge ChargeMode = EWB_AIKickCharge::ThrowDraw;

	/** ChargeMode Setting: name of the charge setting (0..1) of the FieldPlayer profile. */
	UPROPERTY(EditAnywhere, Category = "Kick")
	FName ChargeSetting;

	/** Name of the aim error setting of the FieldPlayer profile (ThrowAimError, ShotAimError). Empty: no error. */
	UPROPERTY(EditAnywhere, Category = "Kick")
	FName AimErrorSetting;

	/** True: a kick into a wall, it needs a destruction token. */
	UPROPERTY(EditAnywhere, Category = "Kick")
	bool bDestructionAction = false;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

/** Target rule of WB Throw: one per branch of BT_Lancer (devis IA champ, lot 5). */
UENUM()
enum class EWB_AIThrowTarget : uint8
{
	/** Clear a blocked path: opposite to the destination (TargetLocation), +/- ClearPathThrowTolerance. */
	ClearPath UMETA(DisplayName = "Clear path"),
	/** Sentinel: draw (AI.Draw.SentinelThrowTarget) between the enemy carrier path to the own goal and the carrier; not in view: drop. */
	Sentinel UMETA(DisplayName = "Sentinel"),
	/** Defense harass: on its chase target (ChaseTarget); not in view: drop. */
	DefenseHarass UMETA(DisplayName = "Defense harass"),
	/** Scout harass: nearest enemy within ScoutHarassRange, else the enemy goalkeeper; none in view: drop. */
	ScoutHarass UMETA(DisplayName = "Scout harass"),
	/** Team with the ball: 1. enemy nearest to the carrier; 2. nearest to the thrower; 3. farthest; 4. enemy goalkeeper within AttackThrowGoalkeeperRange; 5. into the void, away from the enemy goal. */
	Attack UMETA(DisplayName = "Attack"),
	/** Default defense: enemy nearest to the enemy carrier (the carrier excluded); without carrier, nearest to the thrower; else drop. */
	DefenseDefault UMETA(DisplayName = "Defense default")
};

/**
 * Throw of the held object (BT_Lancer): picks the target of its rule (a target is valid within ThrowMaxRange with a clear throw line, IsThrowLineClear),
 * writes ThrowTarget (the actor, None for a point) and the aim point to TargetKey (ThrowPoint), then throws like WB Charged Kick. No valid target: drop.
 * After the throw, ThrowContext goes back to None.
 */
UCLASS(meta = (DisplayName = "WB Throw"))
class WRECKINGBALL_API UBTTask_WBThrow : public UBTTask_WBChargedKick
{
	GENERATED_BODY()

public:
	UBTTask_WBThrow();

	/** Target rule. */
	UPROPERTY(EditAnywhere, Category = "Throw")
	EWB_AIThrowTarget Target = EWB_AIThrowTarget::Attack;

	virtual FString GetStaticDescription() const override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual void EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory) override;

private:
	/** Aim point of the rule. False: drop (no valid target). OutActor: the target actor (None for a point). OutLabel: which item of the rule, for the log. */
	bool PickTarget(const UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FVector& OutPoint, AActor*& OutActor, FString& OutLabel) const;
};

/** Passes the ball to an ally (Actor key, PassTarget). */
UCLASS(meta = (DisplayName = "WB Pass"))
class WRECKINGBALL_API UBTTask_WBPass : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBPass();

	/** Receiver: an Actor key. */
	UPROPERTY(EditAnywhere, Category = "Pass")
	FBlackboardKeySelector ReceiverKey;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
};

/** Feint of the carrier (devis feinte), sideways away from an enemy (Actor key, NearestEnemy). Same command as the humans. */
UCLASS(meta = (DisplayName = "WB Feint"))
class WRECKINGBALL_API UBTTask_WBFeint : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBFeint();

	/** Enemy to avoid: an Actor key. */
	UPROPERTY(EditAnywhere, Category = "Feint")
	FBlackboardKeySelector AvoidKey;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

/** Turns toward an Actor or Vector key. Succeeds once facing it (ShootAimTolerance of the profile). */
UCLASS(meta = (DisplayName = "WB Face"))
class WRECKINGBALL_API UBTTask_WBFace : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBFace();

	/** What to face: an Actor or Vector key. */
	UPROPERTY(EditAnywhere, Category = "Face")
	FBlackboardKeySelector TargetKey;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

/** Root branch "Committed action": waits for the throw or the Dash in progress to end, then clears CommittedAction. */
UCLASS(meta = (DisplayName = "WB Finish Committed Action"))
class WRECKINGBALL_API UBTTask_WBFinishCommitted : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBFinishCommitted();

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

// ---- Situations (devis IA champ, lot 4) ----

/** Goes for the ball (BallLocation): NavMesh path, then walks straight into it within GrabRange (the catch is automatic). Succeeds once the bot holds it. */
UCLASS(meta = (DisplayName = "WB Go To Ball"))
class WRECKINGBALL_API UBTTask_WBGoToBall : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBGoToBall();

	/** Walk, sprint, or sprint while far. */
	UPROPERTY(EditAnywhere, Category = "Move")
	EWB_AIMoveSpeed Speed = EWB_AIMoveSpeed::Walk;

	/** SprintIfFar: name of the distance setting of the FieldPlayer profile (e.g. FreeBallSprintDistance). */
	UPROPERTY(EditAnywhere, Category = "Move")
	FName SprintDistanceSetting;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

/**
 * Kickoff Dash of the taker: walks around the ball (side chosen from its position, KickoffDashBallClearance away), then up its side lane toward the
 * opponent in front, and Dashes on it once within KickoffDashRange with a line clear of the ball (or a tackle when the opponent is on the ball). Without an opening after KickoffDashMaxWait it gives up. At the end (Dash done or given
 * up) the coordinator switches its KickoffChoice to Sprint: it then goes for the ball.
 */
UCLASS(meta = (DisplayName = "WB Kickoff Dash"))
class WRECKINGBALL_API UBTTask_WBKickoffDash : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBKickoffDash();

	/** Opponent to Dash on (DashTarget). */
	UPROPERTY(EditAnywhere, Category = "Dash")
	FBlackboardKeySelector TargetKey;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
	virtual void EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory) override;
};

/**
 * Receiver of a pass: runs to PassReceivePoint, faces the ball, and walks into it when close. In the enemy zone within ReceiverShootOrientDistance of the
 * enemy goal, it turns toward the goal instead, in ReceiverShootOrientTime, to shoot at once. Holds until the tree aborts it (pass over).
 */
UCLASS(meta = (DisplayName = "WB Receive Pass"))
class WRECKINGBALL_API UBTTask_WBReceivePass : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBReceivePass();

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

/** Spot of the field computed by WB Field Spot. */
UENUM()
enum class EWB_AIFieldSpot : uint8
{
	/** Middle of its band (MyBand), level with the bot: keep or go back to its band. */
	OwnBand UMETA(DisplayName = "Own band"),
	/** Ally goalkeeper with the ball: reception triangle from the Center bot, inside the allied zone. */
	GoalkeeperTriangle UMETA(DisplayName = "Goalkeeper triangle"),
	/** Enemy goalkeeper with the ball: center of the triangle of the enemy field players (the presser). */
	TriangleCenter UMETA(DisplayName = "Triangle center"),
	/** Border between the allied zone and the rest of the field, in its band. */
	ZoneBorder UMETA(DisplayName = "Zone border")
};

/** Goes to a spot of the field (bands and zones of AWB_FieldLayout), writes it to TargetLocation, and holds it facing the ball (or succeeds on arrival). */
UCLASS(meta = (DisplayName = "WB Field Spot"))
class WRECKINGBALL_API UBTTask_WBFieldSpot : public UBTTask_WBBase
{
	GENERATED_BODY()

public:
	UBTTask_WBFieldSpot();

	/** Which spot. */
	UPROPERTY(EditAnywhere, Category = "Spot")
	EWB_AIFieldSpot Spot = EWB_AIFieldSpot::OwnBand;

	/** Walk, sprint, or sprint while far. */
	UPROPERTY(EditAnywhere, Category = "Move")
	EWB_AIMoveSpeed Speed = EWB_AIMoveSpeed::Walk;

	/** SprintIfFar: name of the distance setting of the FieldPlayer profile. */
	UPROPERTY(EditAnywhere, Category = "Move")
	FName SprintDistanceSetting;

	/** True: holds the spot (following it when it moves) until the tree aborts the task. False: succeeds on arrival. */
	UPROPERTY(EditAnywhere, Category = "Move")
	bool bHold = true;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

	/** The spot for the bot of OwnerComp now. False when it cannot be computed (no field layout, no band). */
	bool ComputeSpot(const UBehaviorTreeComponent& OwnerComp, const AWB_SoccerAIController_Base& Bot, FVector& OutSpot) const;

protected:
	virtual EBTNodeResult::Type StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory) override;
	virtual EBTNodeResult::Type TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds) override;
};

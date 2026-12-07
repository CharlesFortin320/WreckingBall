#include "AI/FieldPlayer/BT/WB_FieldBTNodes.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/FieldPlayer/BT/WB_FieldBTUtils.h"
#include "AI/FieldPlayer/WB_FieldAIMeasureLibrary.h"
#include "AI/FieldPlayer/WB_FieldPlayerAISettings.h"
#include "AI/Team/WB_TeamCoordinatorComponent.h"
#include "AI/WB_SoccerAIController_Base.h"
#include "AI/WB_SoccerAIProfile.h"
#include "AI/Debug/WB_AIDebugTags.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Ball/WB_BallPossessionSubsystem.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "TimerManager.h"
#include "Match/FieldLayout/WB_FieldLayout.h"
#include "Match/WB_TeamGoalComponent.h"
#include "Match/WB_TeamZoneComponent.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Player/Feint/WB_PlayerFeintComponent.h"
#include "Player/Kick/WB_KickProfile.h"
#include "Player/WB_PlayerProfileLibrary.h"
#include "Player/State/WB_PlayerStateComponent.h"
#include "Player/State/WB_PlayerStateTags.h"

namespace
{
	FWB_FieldTaskMemory& Mem(uint8* NodeMemory)
	{
		return *reinterpret_cast<FWB_FieldTaskMemory*>(NodeMemory);
	}

	void ResolveKey(FBlackboardKeySelector& Key, UBehaviorTree& Asset)
	{
		if (const UBlackboardData* Blackboard = Asset.GetBlackboardAsset())
		{
			Key.ResolveSelectedKey(*Blackboard);
		}
	}

	UWB_TeamCoordinatorComponent* CoordinatorOf(const AWB_SoccerAIController_Base& Bot)
	{
		return UWB_TeamCoordinatorComponent::GetTeamCoordinator(&Bot, Bot.GetTeamIndex());
	}

	bool StateIs(const AWB_SoccerAIController_Base& Bot, const FGameplayTag& Tag)
	{
		const UWB_PlayerStateComponent* State = Bot.GetPlayerStateComponent();
		return State && State->IsInState(Tag);
	}

	void LogBranch(const UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, const FString& Text)
	{
		if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
		{
			Debug->AddLogEntry(&Bot, EWB_AILogKind::Branch, Text);
		}
	}

	/**
	 * Blocked path (lot 9): the move of the task reported a physics object in the way (FieldMoveTo). The bot takes it, then the root branch "Object in hands"
	 * throws it away from the destination (ThrowContext ClearPath). Returns true while it handles the object (the task does nothing else meanwhile).
	 * OutResult: Failed once the object is held (the tree evaluates again), InProgress otherwise.
	 */
	bool HandlePathBlocker(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds, EBTNodeResult::Type& OutResult)
	{
		OutResult = EBTNodeResult::InProgress;
		AActor* Blocker = Bot.GetPathBlocker();
		const APawn* Me = Bot.GetPawn();
		const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
		UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
		if (!Blocker || !Me || !Profile || !Blackboard)
		{
			Memory.bClearingPath = false;
			return false;
		}
		UWB_PlayerStateComponent* State = Bot.GetPlayerStateComponent();
		if (Memory.bClearingPath && State->IsHoldingAnything() && !Bot.GetCommands()->IsHoldingBall())
		{
			// Held: thrown away from the destination by BT_Lancer (ClearPath).
			Blackboard->SetValueAsVector(WBFieldKeys::TargetLocation, Bot.GetLastFieldMoveTarget());
			Blackboard->SetValueAsObject(WBFieldKeys::HeldObject, UWB_FieldAIMeasureLibrary::GetHeldObject(Me));
			Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(EWB_ThrowContext::ClearPath));
			Bot.ConsumePathBlocker();
			Memory.bClearingPath = false;
			OutResult = EBTNodeResult::Failed;
			return true;
		}
		const FWB_FieldPlayerAISettings& Settings = Profile->FieldPlayer;
		if (State->IsHoldingAnything() || FVector::Dist2D(Blocker->GetActorLocation(), Me->GetActorLocation()) > Settings.PathBlockProbeDistance * 2.f)
		{
			// Holds the ball (or something else), or the object is gone: the way is free again, or the bot pushes through.
			Bot.ConsumePathBlocker();
			Memory.bClearingPath = false;
			return false;
		}
		if (!Memory.bClearingPath)
		{
			Memory.bClearingPath = true;
			Memory.Value2 = Memory.Elapsed;
			LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Path blocked by %s: clears it"), *Blocker->GetName()));
		}
		// Go to the near side of the object, face it, grab (a new try every half second, technical cadence).
		FVector Origin;
		FVector Extent;
		Blocker->GetActorBounds(true, Origin, Extent);
		const FVector Closest = FBox(Origin - Extent, Origin + Extent).GetClosestPointTo(Me->GetActorLocation());
		if (Bot.FieldMoveTo(Closest, false, Profile->GrabRange * 0.5f))
		{
			Bot.FieldTurnToward(Origin - Me->GetActorLocation(), DeltaSeconds);
			if (Memory.Elapsed >= Memory.Value2)
			{
				Bot.GetCommands()->Grab();
				Memory.Value2 = Memory.Elapsed + 0.5f;
			}
		}
		return true;
	}
}

// ---- Coordinator link ----

UBTService_WBCoordinatorLink::UBTService_WBCoordinatorLink()
{
	NodeName = TEXT("Coordinator");
	bNotifyBecomeRelevant = true;
	bNotifyTick = false;
}

void UBTService_WBCoordinatorLink::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	if (AWB_SoccerAIController_Base* Bot = WBFieldBT::GetBot(OwnerComp))
	{
		if (UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(*Bot))
		{
			Coordinator->UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
		}
	}
}

FString UBTService_WBCoordinatorLink::GetStaticDescription() const
{
	return TEXT("The team coordinator writes the Blackboard keys (events, light and slow timers).");
}

// ---- Base ----

UBTTask_WBBase::UBTTask_WBBase()
{
	bNotifyTick = true;
	bNotifyTaskFinished = true;
}

EBTNodeResult::Type UBTTask_WBBase::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	FWB_FieldTaskMemory& Memory = Mem(NodeMemory);
	Memory = FWB_FieldTaskMemory();
	AWB_SoccerAIController_Base* Bot = WBFieldBT::GetBot(OwnerComp);
	if (!Bot || !Bot->GetCommands() || !Bot->GetPlayerStateComponent())
	{
		return EBTNodeResult::Failed;
	}
	if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
	{
		Debug->ReportActiveTask(Bot, this);
	}
	// The end of the task (EndFieldTask) runs in OnTaskFinished, whatever the result.
	return StartFieldTask(OwnerComp, *Bot, Memory);
}

void UBTTask_WBBase::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	FWB_FieldTaskMemory& Memory = Mem(NodeMemory);
	AWB_SoccerAIController_Base* Bot = WBFieldBT::GetBot(OwnerComp);
	if (!Bot || !Bot->GetCommands() || !Bot->GetPlayerStateComponent())
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}
	// Ticks stop while the tree is paused: the time in pause does not count.
	Memory.Elapsed += DeltaSeconds;
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	if (!bNoMaxDuration && Settings && Settings->TaskMaxDuration > 0.f && Memory.Elapsed > Settings->TaskMaxDuration)
	{
		if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
		{
			Debug->AddLogEntry(Bot, EWB_AILogKind::Branch, FString::Printf(TEXT("%s: longer than TaskMaxDuration (%.1f s), falls back to the next branch"),
				*(TaskLabel.IsEmpty() ? GetNodeName() : TaskLabel), Settings->TaskMaxDuration));
		}
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}
	EBTNodeResult::Type Result = EBTNodeResult::InProgress;
	if (!HandlePathBlocker(OwnerComp, *Bot, Memory, DeltaSeconds, Result))
	{
		Result = TickFieldTask(OwnerComp, *Bot, Memory, DeltaSeconds);
	}
	if (Result != EBTNodeResult::InProgress)
	{
		FinishLatentTask(OwnerComp, Result);
	}
}

void UBTTask_WBBase::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
	if (TaskResult != EBTNodeResult::InProgress)
	{
		EndFieldTask(OwnerComp, WBFieldBT::GetBot(OwnerComp), Mem(NodeMemory));
	}
	Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);
}

EBTNodeResult::Type UBTTask_WBBase::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	return EBTNodeResult::Aborted;
}

void UBTTask_WBBase::EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory)
{
	if (Bot)
	{
		Bot->FieldStop();
		if (Memory.bClearingPath)
		{
			Bot->ConsumePathBlocker();
			Memory.bClearingPath = false;
		}
		if (Memory.bHasToken)
		{
			if (UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(*Bot))
			{
				Coordinator->ReleaseDestructionToken(Bot->GetPawn());
			}
			Memory.bHasToken = false;
		}
	}
}

bool UBTTask_WBBase::GetKeyLocation(const UBehaviorTreeComponent& OwnerComp, const FBlackboardKeySelector& Key, FVector& OutLocation)
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Blackboard || Key.GetSelectedKeyID() == FBlackboard::InvalidKey)
	{
		return false;
	}
	if (Key.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
	{
		const AActor* Actor = Cast<AActor>(Blackboard->GetValue<UBlackboardKeyType_Object>(Key.GetSelectedKeyID()));
		if (!Actor)
		{
			return false;
		}
		OutLocation = Actor->GetActorLocation();
		return true;
	}
	if (!Blackboard->IsVectorValueSet(Key.GetSelectedKeyID()))
	{
		return false;
	}
	OutLocation = Blackboard->GetValue<UBlackboardKeyType_Vector>(Key.GetSelectedKeyID());
	return true;
}

void UBTTask_WBBase::SetCommitted(UBehaviorTreeComponent& OwnerComp, bool bCommitted)
{
	if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
	{
		Blackboard->SetValueAsBool(WBFieldKeys::CommittedAction, bCommitted);
	}
}

// ---- Move To ----

UBTTask_WBMoveTo::UBTTask_WBMoveTo()
{
	NodeName = TEXT("WB Move To");
	TargetKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBMoveTo, TargetKey));
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBMoveTo, TargetKey), AActor::StaticClass());
}

void UBTTask_WBMoveTo::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(TargetKey, Asset);
	bNoMaxDuration = bNoMaxDuration || bHoldOnArrival;
}

EBTNodeResult::Type UBTTask_WBMoveTo::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Target;
	return GetKeyLocation(OwnerComp, TargetKey, Target) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

EBTNodeResult::Type UBTTask_WBMoveTo::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	FVector Target;
	if (!GetKeyLocation(OwnerComp, TargetKey, Target))
	{
		return EBTNodeResult::Failed;
	}
	const APawn* Me = Bot.GetPawn();
	bool bSprint = Speed == EWB_AIMoveSpeed::Sprint;
	if (Speed == EWB_AIMoveSpeed::SprintIfFar && Me)
	{
		float SprintDistance = 0.f;
		bSprint = WBFieldBT::ReadSetting(OwnerComp, SprintDistanceSetting, SprintDistance) && FVector::Dist2D(Me->GetActorLocation(), Target) > SprintDistance;
	}
	// No sprint before the energy is back to 100 % (game rule, IsExhausted).
	bSprint = bSprint && !Bot.GetCommands()->IsExhausted();
	float Acceptance = -1.f;
	if (!AcceptanceSetting.IsNone())
	{
		WBFieldBT::ReadSetting(OwnerComp, AcceptanceSetting, Acceptance);
	}
	if (!Bot.FieldMoveTo(Target, bSprint, Acceptance))
	{
		return EBTNodeResult::InProgress;
	}
	if (!bHoldOnArrival)
	{
		return EBTNodeResult::Succeeded;
	}
	FVector Ball;
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (Me && Blackboard && Blackboard->IsVectorValueSet(WBFieldKeys::BallLocation))
	{
		Ball = Blackboard->GetValueAsVector(WBFieldKeys::BallLocation);
		Bot.FieldTurnToward(Ball - Me->GetActorLocation(), DeltaSeconds);
	}
	return EBTNodeResult::InProgress;
}

FString UBTTask_WBMoveTo::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s -> %s%s"), *TaskLabel, *TargetKey.SelectedKeyName.ToString(), bHoldOnArrival ? TEXT(" (hold)") : TEXT(""));
}

// ---- Hold ----

UBTTask_WBHold::UBTTask_WBHold()
{
	NodeName = TEXT("WB Hold");
	bNoMaxDuration = true;
}

EBTNodeResult::Type UBTTask_WBHold::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	Bot.FieldStop();
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBHold::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const APawn* Me = Bot.GetPawn();
	if (Me && Blackboard && Blackboard->IsVectorValueSet(WBFieldKeys::BallLocation))
	{
		Bot.FieldTurnToward(Blackboard->GetValueAsVector(WBFieldKeys::BallLocation) - Me->GetActorLocation(), DeltaSeconds);
	}
	return EBTNodeResult::InProgress;
}

// ---- Placeholder ----

UBTTask_WBPlaceholder::UBTTask_WBPlaceholder()
{
	NodeName = TEXT("WB Placeholder");
}

EBTNodeResult::Type UBTTask_WBPlaceholder::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
	{
		Debug->AddLogEntry(&Bot, EWB_AILogKind::Branch, FString::Printf(TEXT("%s: not built yet (%s), the bot holds its spot"), *TaskLabel, *PlannedLot));
	}
	return Super::StartFieldTask(OwnerComp, Bot, Memory);
}

FString UBTTask_WBPlaceholder::GetStaticDescription() const
{
	return FString::Printf(TEXT("Placeholder: %s (%s)"), *TaskLabel, *PlannedLot);
}

// ---- Dash At ----

namespace
{
	/** Fires a Dash toward Target: charged or tap (AI.Draw.DashCharge), with the aim error of the profile. */
	void FireDash(const UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, const FWB_FieldPlayerAISettings& Settings, const FVector& Target)
	{
		float Charge = 1.f;
		float AimError = 0.f;
		if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
		{
			const int32 Choice = Debug->DrawWeighted(&Bot, WBAITags::DrawDashCharge(), { TEXT("Charged"), TEXT("Tap") }, { Settings.DashChargedWeight, Settings.DashTapWeight });
			Charge = Choice == 0 ? 1.f : 0.f;
			AimError = Debug->RandomRange(&Bot, -Settings.DashAimError, Settings.DashAimError);
		}
		const FVector Direction = (Target - Bot.GetPawn()->GetActorLocation()).GetSafeNormal2D().RotateAngleAxis(AimError, FVector::UpVector);
		Bot.FieldStop();
		Bot.GetCommands()->SetFacingDirection(Direction);
		Bot.GetCommands()->DashWithCharge(Charge);
	}

	/** Reports a wall Dash to the team once the Dash is over: the wall still standing counts for the unbreakable memory. */
	void ReportWallDashWhenOver(AWB_SoccerAIController_Base& Bot, UWB_TeamCoordinatorComponent* Coordinator, AActor* Wall)
	{
		UWorld* World = Bot.GetWorld();
		if (!World || !Coordinator || !Wall)
		{
			return;
		}
		TWeakObjectPtr<AWB_SoccerAIController_Base> WeakBot(&Bot);
		TWeakObjectPtr<UWB_TeamCoordinatorComponent> WeakCoordinator(Coordinator);
		TWeakObjectPtr<AActor> WeakWall(Wall);
		TSharedRef<FTimerHandle> Handle = MakeShared<FTimerHandle>();
		// Technical polling cadence of the end of the Dash.
		World->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateLambda([WeakBot, WeakCoordinator, WeakWall, Handle, World]()
		{
			if (WeakBot.IsValid() && StateIs(*WeakBot, WBTags::Player_State_Dashing))
			{
				return;
			}
			if (WeakBot.IsValid() && WeakCoordinator.IsValid() && WeakWall.IsValid())
			{
				WeakCoordinator->ReportWallDash(WeakBot->GetPawn(), WeakWall.Get());
			}
			World->GetTimerManager().ClearTimer(*Handle);
		}), 0.1f, true);
	}
}

UBTTask_WBDashAt::UBTTask_WBDashAt()
{
	NodeName = TEXT("WB Dash At");
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBDashAt, TargetKey), AActor::StaticClass());
}

void UBTTask_WBDashAt::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(TargetKey, Asset);
}

FString UBTTask_WBDashAt::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s -> Dash on %s (%s)%s%s"), *TaskLabel, *TargetKey.SelectedKeyName.ToString(), *UEnum::GetDisplayValueAsText(Pick).ToString(),
		bWallDash ? TEXT(", wall") : TEXT(""), MinEnergySetting.IsNone() ? TEXT("") : *FString::Printf(TEXT(", energy >= %s"), *MinEnergySetting.ToString()));
}

AActor* UBTTask_WBDashAt::GetTarget(const UBehaviorTreeComponent& OwnerComp) const
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	return Blackboard ? Cast<AActor>(Blackboard->GetValue<UBlackboardKeyType_Object>(TargetKey.GetSelectedKeyID())) : nullptr;
}

EBTNodeResult::Type UBTTask_WBDashAt::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Me = Bot.GetPawn();
	UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
	if (!Settings || !Blackboard || !Me || !Coordinator)
	{
		return EBTNodeResult::Failed;
	}
	if (!MinEnergySetting.IsNone())
	{
		float MinEnergy = 0.f;
		if (WBFieldBT::ReadSetting(OwnerComp, MinEnergySetting, MinEnergy) && Bot.GetCommands()->GetEnergyPercent() < MinEnergy)
		{
			return EBTNodeResult::Failed;
		}
	}
	if (Pick != EWB_AIDashPick::Key)
	{
		// Pick of the task, written to the key (DashTarget): the Dash target of the whiteboard.
		TArray<APawn*> Members;
		TArray<APawn*> Opponents;
		Coordinator->GatherFieldPlayers(Members, Opponents);
		float Distance = 0.f;
		APawn* Picked = nullptr;
		if (Pick == EWB_AIDashPick::ScoutHarass)
		{
			Picked = UWB_FieldAIMeasureLibrary::FindNearestPawn(Me->GetActorLocation(), Opponents, Distance);
			if (!Picked || Distance > Settings->ScoutHarassRange)
			{
				const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(Me);
				Picked = Roster ? Roster->GetGoalkeeperOfTeam(1 - Bot.GetTeamIndex()) : nullptr;
			}
		}
		else if (const AActor* Carrier = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::Carrier)))
		{
			Picked = UWB_FieldAIMeasureLibrary::FindNearestPawn(Carrier->GetActorLocation(), Opponents, Distance);
			if (Distance > Settings->SupportHelpEnemyDistance)
			{
				Picked = nullptr;
			}
		}
		if (!Picked)
		{
			return EBTNodeResult::Failed;
		}
		Blackboard->SetValueAsObject(TargetKey.SelectedKeyName, Picked);
	}
	AActor* Target = GetTarget(OwnerComp);
	if (!Target)
	{
		return bSucceedWhenNoTarget ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
	}
	if (bWallDash && Coordinator->IsWallKnownUnbreakable(Target))
	{
		return EBTNodeResult::Failed;
	}
	if (!bApproach && !Fire(OwnerComp, Bot, Memory, Target->GetActorLocation()))
	{
		return EBTNodeResult::Failed;
	}
	return EBTNodeResult::InProgress;
}

bool UBTTask_WBDashAt::Fire(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, const FVector& AimPoint)
{
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	if (!Settings || !Bot.GetPlayerStateComponent()->CanEnterState(WBTags::Player_State_Dashing) || Bot.GetCommands()->IsExhausted())
	{
		return false;
	}
	if (bWallDash && !Memory.bHasToken)
	{
		UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
		if (!Coordinator || !Coordinator->RequestDestructionToken(Bot.GetPawn()))
		{
			return false;
		}
		Memory.bHasToken = true;
	}
	FireDash(OwnerComp, Bot, *Settings, AimPoint);
	// The Dash target of the whiteboard: read by WB Finish Committed Action (missed Dash).
	if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
	{
		Blackboard->SetValueAsObject(WBFieldKeys::DashTarget, GetTarget(OwnerComp));
	}
	// The Dash state starts in the frame of the command and lasts a fraction of a second: confirm it at once.
	if (StateIs(Bot, WBTags::Player_State_Dashing))
	{
		Memory.Phase = 2;
		SetCommitted(OwnerComp, true);
	}
	else
	{
		Memory.Phase = 1;
		Memory.Value = Memory.Elapsed;
	}
	return true;
}

EBTNodeResult::Type UBTTask_WBDashAt::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	const APawn* Me = Bot.GetPawn();
	AActor* Target = GetTarget(OwnerComp);
	const bool bDashing = StateIs(Bot, WBTags::Player_State_Dashing);
	switch (Memory.Phase)
	{
	case 1:
		// Fired, waiting for the Dash to start. Committed only once it runs (WB Finish Committed clears the key).
		if (bDashing)
		{
			Memory.Phase = 2;
			SetCommitted(OwnerComp, true);
			return EBTNodeResult::InProgress;
		}
		// The Dash never started (refused): technical time out of half a second.
		return Memory.Elapsed - Memory.Value > 0.5f ? EBTNodeResult::Failed : EBTNodeResult::InProgress;
	case 2:
		return bDashing ? EBTNodeResult::InProgress : EBTNodeResult::Succeeded;
	default:
		break;
	}
	if (!Settings || !Me || !Target)
	{
		return EBTNodeResult::Failed;
	}
	APawn* TargetPawn = Cast<APawn>(Target);
	const UWB_PlayerFeintComponent* Feint = TargetPawn ? TargetPawn->FindComponentByClass<UWB_PlayerFeintComponent>() : nullptr;
	const bool bFeinting = Feint && Feint->IsFeinting();

	if (Memory.Phase == 3)
	{
		// Feint read: waits for its end, then reacts after FeintReactionDelay.
		Bot.FieldStop();
		Bot.FieldTurnToward(Target->GetActorLocation() - Me->GetActorLocation(), DeltaSeconds);
		if (bFeinting)
		{
			Memory.Value = Memory.Elapsed + Settings->FeintReactionDelay;
		}
		else if (Memory.Elapsed >= Memory.Value)
		{
			Memory.Phase = 0;
			Memory.Value2 = 0.f;
		}
		return EBTNodeResult::InProgress;
	}

	// Phase 0: approach into Dash reach.
	if (TargetPawn)
	{
		if (bFeinting && Memory.Value2 == 0.f)
		{
			// The target feints: fooled (Dashes anyway, the feint makes it miss) or read (waits). One draw per feint seen.
			UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
			const bool bRead = Debug && Debug->DrawWeighted(&Bot, WBAITags::DrawFeintRead(), { TEXT("Fooled"), TEXT("Read") },
				{ Settings->FeintFooledWeight, Settings->FeintReadWeight }) == 1;
			Memory.Value2 = 1.f;
			if (bRead)
			{
				Memory.Phase = 3;
				Memory.Value = Memory.Elapsed + Settings->FeintReactionDelay;
				return EBTNodeResult::InProgress;
			}
		}
		FVector AimPoint;
		if (Bot.EvaluateDash(TargetPawn, AimPoint) && Fire(OwnerComp, Bot, Memory, AimPoint))
		{
			return EBTNodeResult::InProgress;
		}
		if (Bot.DashBlockReason == FName(TEXT("Too close")))
		{
			// Inside the minimum run-up of the Dash: steps back to the run-up distance (Dash settings of the player and of the profile).
			const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
			const ACharacter* MyCharacter = Bot.GetCharacter();
			const float RunUp = Bot.GetCommands()->GetDashMinRunUp() + (Profile ? Profile->DashRunUpMargin * 2.f : 0.f)
				+ (MyCharacter ? MyCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius() * 2.f : 0.f);
			FVector Away = (Me->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
			if (Away.IsNearlyZero())
			{
				Away = -Me->GetActorForwardVector();
			}
			Bot.FieldMoveTo(Target->GetActorLocation() + Away * RunUp, false, 0.f);
			return EBTNodeResult::InProgress;
		}
		const bool bSprint = FVector::Dist2D(Me->GetActorLocation(), Target->GetActorLocation()) > Settings->ChaseSprintDistance && !Bot.GetCommands()->IsExhausted();
		Bot.FieldMoveTo(Target->GetActorLocation(), bSprint, 0.f);
		return EBTNodeResult::InProgress;
	}
	// A wall: Dash once within WallDashRange of its near side.
	FVector Origin;
	FVector Extent;
	Target->GetActorBounds(true, Origin, Extent);
	const FVector Closest = FBox(Origin - Extent, Origin + Extent).GetClosestPointTo(Me->GetActorLocation());
	if (FVector::Dist2D(Closest, Me->GetActorLocation()) <= Settings->WallDashRange)
	{
		if (!Fire(OwnerComp, Bot, Memory, Origin) && bWallDash && !Memory.bHasToken)
		{
			return EBTNodeResult::Failed;
		}
		return EBTNodeResult::InProgress;
	}
	Bot.FieldMoveTo(Closest, false, Settings->WallDashRange * 0.8f);
	return EBTNodeResult::InProgress;
}

void UBTTask_WBDashAt::EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory)
{
	if (Bot && bWallDash && Memory.Phase >= 1 && Memory.Phase <= 2)
	{
		// The wall still stands after the Dash: one more for the unbreakable memory of the team. The task may end before the Dash (Committed action).
		AActor* Wall = GetTarget(OwnerComp);
		if (Wall && IsValid(Wall))
		{
			ReportWallDashWhenOver(*Bot, CoordinatorOf(*Bot), Wall);
		}
	}
	Super::EndFieldTask(OwnerComp, Bot, Memory);
}

// ---- Grab ----

UBTTask_WBGrab::UBTTask_WBGrab()
{
	NodeName = TEXT("WB Grab");
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBGrab, TargetKey), AActor::StaticClass());
}

void UBTTask_WBGrab::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(TargetKey, Asset);
}

EBTNodeResult::Type UBTTask_WBGrab::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Target;
	return GetKeyLocation(OwnerComp, TargetKey, Target) && !Bot.GetPlayerStateComponent()->IsHoldingAnything() ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

EBTNodeResult::Type UBTTask_WBGrab::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	AActor* Object = Blackboard ? Cast<AActor>(Blackboard->GetValue<UBlackboardKeyType_Object>(TargetKey.GetSelectedKeyID())) : nullptr;
	const APawn* Me = Bot.GetPawn();
	const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
	if (!Object || !Me || !Profile)
	{
		return EBTNodeResult::Failed;
	}
	if (Bot.GetPlayerStateComponent()->IsHoldingAnything())
	{
		AActor* Held = UWB_FieldAIMeasureLibrary::GetHeldObject(Me);
		Blackboard->SetValueAsObject(WBFieldKeys::HeldObject, Held ? Held : Object);
		Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(ThrowContext));
		return EBTNodeResult::Succeeded;
	}
	// Close enough (GrabRange of the profile): face the object and grab.
	if (Bot.FieldMoveTo(Object->GetActorLocation(), false, Profile->GrabRange))
	{
		Bot.FieldTurnToward(Object->GetActorLocation() - Me->GetActorLocation(), DeltaSeconds);
		// One grab, then a new try every half second (technical cadence) while the object is not in hands.
		if (Memory.Phase == 0 || Memory.Elapsed - Memory.Value > 0.5f)
		{
			Bot.GetCommands()->Grab();
			Memory.Phase = 1;
			Memory.Value = Memory.Elapsed;
		}
	}
	return EBTNodeResult::InProgress;
}

// ---- Charged Kick ----

UBTTask_WBChargedKick::UBTTask_WBChargedKick()
{
	NodeName = TEXT("WB Charged Kick");
	TargetKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBChargedKick, TargetKey));
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBChargedKick, TargetKey), AActor::StaticClass());
}

void UBTTask_WBChargedKick::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(TargetKey, Asset);
}

EBTNodeResult::Type UBTTask_WBChargedKick::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
	if (!Settings || Bot.IsChargingKick())
	{
		return EBTNodeResult::Failed;
	}
	if (bDestructionAction)
	{
		UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
		if (!Coordinator || !Coordinator->RequestDestructionToken(Bot.GetPawn()))
		{
			return EBTNodeResult::Failed;
		}
		Memory.bHasToken = true;
	}
	auto RandomCharge = [&]() { return Debug ? Debug->RandomRange(&Bot, Settings->ThrowChargeMin, Settings->ThrowChargeMax) : Settings->ThrowChargeMax; };
	switch (ChargeMode)
	{
	case EWB_AIKickCharge::Setting:
		WBFieldBT::ReadSetting(OwnerComp, ChargeSetting, Memory.Value);
		break;
	case EWB_AIKickCharge::ThrowDraw:
	{
		// Large / XLarge (rank 3+): always charged. Small / Medium: draw charged / uncharged.
		const int32 Rank = UWB_FieldAIMeasureLibrary::GetActorSizeRank(UWB_FieldAIMeasureLibrary::GetHeldObject(Bot.GetPawn()));
		const bool bCharged = Rank >= 3 || !Debug
			|| Debug->DrawWeighted(&Bot, WBAITags::DrawThrowCharge(), { TEXT("Charged"), TEXT("Uncharged") }, { Settings->ThrowChargedWeight, Settings->ThrowUnchargedWeight }) == 0;
		Memory.Value = bCharged ? RandomCharge() : 0.f;
		break;
	}
	case EWB_AIKickCharge::Charged:
		Memory.Value = RandomCharge();
		break;
	default:
		Memory.Value = 0.f;
		break;
	}
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBChargedKick::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	const APawn* Me = Bot.GetPawn();
	const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
	UWB_PlayerStateComponent* State = Bot.GetPlayerStateComponent();
	UWB_PlayerCommandComponent* Commands = Bot.GetCommands();
	const bool bActing = State->IsInState(WBTags::Player_State_Kicking) || State->IsInState(WBTags::Player_State_Throwing);
	switch (Memory.Phase)
	{
	case 0:
	{
		// Aim (with the aim error drawn once), then press.
		FVector Target;
		FVector Direction = Me->GetActorForwardVector();
		if (GetKeyLocation(OwnerComp, TargetKey, Target))
		{
			Direction = (Target - Me->GetActorLocation()).GetSafeNormal2D();
		}
		float AimError = 0.f;
		if (!AimErrorSetting.IsNone() && WBFieldBT::ReadSetting(OwnerComp, AimErrorSetting, AimError) && AimError > 0.f)
		{
			if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
			{
				Direction = Direction.RotateAngleAxis(Debug->RandomRange(&Bot, -AimError, AimError), FVector::UpVector);
			}
		}
		Bot.FieldStop();
		if (Bot.FieldTurnToward(Direction, DeltaSeconds) <= (Profile ? Profile->ShootAimTolerance : 0.f) || ChargeMode == EWB_AIKickCharge::Drop)
		{
			// The charge rises with the hold time (KickChargeTime of the kick profile, as for a player): Value becomes the release time.
			const UWB_KickProfile* KickProfile = UWB_PlayerProfileLibrary::GetPlayerKickProfile(Me);
			const float ChargePerSecond = KickProfile ? KickProfile->GetChargeStep(1.f) : 0.f;
			if (ChargePerSecond <= 0.f)
			{
				UE_LOG(LogTemp, Warning, TEXT("%s: WB Charged Kick: no kick profile on the player, the kick is cancelled."), *Bot.GetName());
				return EBTNodeResult::Failed;
			}
			Commands->SetFacingDirection(Direction);
			Commands->KickPress();
			Memory.Value = Memory.Elapsed + Memory.Value / ChargePerSecond;
			Memory.Phase = 1;
		}
		return EBTNodeResult::InProgress;
	}
	case 1:
		// Holds until the release time (Value). The kick or throw never started: technical time out of half a second after it.
		if (!bActing && Memory.Elapsed > Memory.Value + 0.5f)
		{
			return EBTNodeResult::Failed;
		}
		if (Memory.Elapsed >= Memory.Value)
		{
			Commands->KickRelease();
			Memory.Phase = 2;
			// Committed once released: the Committed action branch waits for the end of the kick or throw.
			SetCommitted(OwnerComp, true);
		}
		return EBTNodeResult::InProgress;
	default:
		return bActing ? EBTNodeResult::InProgress : EBTNodeResult::Succeeded;
	}
}

// ---- Throw (BT_Lancer, lot 5) ----

UBTTask_WBThrow::UBTTask_WBThrow()
{
	NodeName = TEXT("WB Throw");
	TargetKey.SelectedKeyName = WBFieldKeys::ThrowPoint;
	AimErrorSetting = TEXT("ThrowAimError");
}

FString UBTTask_WBThrow::GetStaticDescription() const
{
	return FString::Printf(TEXT("Throw: %s, charge %s"), *UEnum::GetDisplayValueAsText(Target).ToString(), *UEnum::GetDisplayValueAsText(ChargeMode).ToString());
}

bool UBTTask_WBThrow::PickTarget(const UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FVector& OutPoint, AActor*& OutActor, FString& OutLabel) const
{
	OutActor = nullptr;
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	APawn* Me = Bot.GetPawn();
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
	if (!Settings || !Me || !Blackboard || !Coordinator)
	{
		return false;
	}
	const FVector From = Me->GetActorLocation();
	TArray<AActor*> Ignore{ Me };
	if (AActor* Held = UWB_FieldAIMeasureLibrary::GetHeldObject(Me))
	{
		Ignore.Add(Held);
	}
	// A target is valid within Range, with a clear throw line.
	auto IsInView = [&](const FVector& Point, float Range)
	{
		return FVector::Dist2D(From, Point) <= Range && UWB_FieldAIMeasureLibrary::IsThrowLineClear(Me, From, Point, Settings->ThrowLineBlockMinSizeRank, Ignore);
	};
	auto IsValid = [&](const AActor* Actor, float Range) { return Actor && IsInView(Actor->GetActorLocation(), Range); };
	auto TakeActor = [&](AActor* Actor, const TCHAR* Label)
	{
		OutActor = Actor;
		OutPoint = Actor->GetActorLocation();
		OutLabel = FString::Printf(TEXT("%s (%s)"), Label, *Actor->GetName());
		return true;
	};
	// Aim point of a direction from the thrower (a throw into the void): ThrowMaxRange away, only the direction matters.
	auto TakeDirection = [&](const FVector& Direction, const TCHAR* Label)
	{
		OutPoint = From + Direction.GetSafeNormal2D() * Settings->ThrowMaxRange;
		OutLabel = Label;
		return true;
	};

	TArray<APawn*> Members;
	TArray<APawn*> Opponents;
	Coordinator->GatherFieldPlayers(Members, Opponents);
	const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(Me);
	APawn* EnemyKeeper = Roster ? Roster->GetGoalkeeperOfTeam(1 - Bot.GetTeamIndex()) : nullptr;
	AActor* Ball = Coordinator->GetBall();
	APawn* BallCarrier = Ball ? Cast<APawn>(UWB_BallPossessionSubsystem::GetBallPossessor(Me, Ball)) : nullptr;
	APawn* EnemyCarrier = (BallCarrier && (Opponents.Contains(BallCarrier) || BallCarrier == EnemyKeeper)) ? BallCarrier : nullptr;
	float Distance = 0.f;

	switch (Target)
	{
	case EWB_AIThrowTarget::ClearPath:
	{
		// Opposite to the destination of the move, +/- ClearPathThrowTolerance (drawn from the stream of the bot).
		FVector Away = -Me->GetActorForwardVector();
		if (Blackboard->IsVectorValueSet(WBFieldKeys::TargetLocation))
		{
			Away = From - Blackboard->GetValueAsVector(WBFieldKeys::TargetLocation);
		}
		UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
		const float Angle = Debug ? Debug->RandomRange(&Bot, -Settings->ClearPathThrowTolerance, Settings->ClearPathThrowTolerance) : 0.f;
		return TakeDirection(Away.GetSafeNormal2D().RotateAngleAxis(Angle, FVector::UpVector), TEXT("opposite to the destination"));
	}
	case EWB_AIThrowTarget::Sentinel:
	{
		if (!EnemyCarrier)
		{
			return false;
		}
		UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
		const bool bPath = !Debug || Debug->DrawWeighted(&Bot, WBAITags::DrawSentinelThrowTarget(), { TEXT("Path"), TEXT("Carrier") },
			{ Settings->SentinelThrowPathWeight, Settings->SentinelThrowCarrierWeight }) == 0;
		const UWB_TeamGoalComponent* OwnGoal = Bot.GetGoalToDefend();
		if (bPath && OwnGoal)
		{
			const FVector Carrier = EnemyCarrier->GetActorLocation();
			const FVector PathPoint = Carrier + (OwnGoal->GetAimLocation() - Carrier).GetSafeNormal2D() * Settings->SentinelThrowPathLead;
			if (!IsInView(PathPoint, Settings->ThrowMaxRange))
			{
				return false;
			}
			OutPoint = PathPoint;
			OutLabel = TEXT("carrier path to the goal");
			return true;
		}
		return IsValid(EnemyCarrier, Settings->ThrowMaxRange) && TakeActor(EnemyCarrier, TEXT("the carrier"));
	}
	case EWB_AIThrowTarget::DefenseHarass:
	{
		// The Sentinel without energy throws on the shield thief; the exhausted chaser on its target.
		if (AActor* Thief = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::ShieldThief)); IsValid(Thief, Settings->ThrowMaxRange))
		{
			return TakeActor(Thief, TEXT("the shield thief"));
		}
		AActor* Chased = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::ChaseTarget));
		return IsValid(Chased, Settings->ThrowMaxRange) && TakeActor(Chased, TEXT("its chase target"));
	}
	case EWB_AIThrowTarget::ScoutHarass:
	{
		APawn* Nearest = UWB_FieldAIMeasureLibrary::FindNearestPawn(From, Opponents, Distance);
		if (IsValid(Nearest, FMath::Min(Settings->ScoutHarassRange, Settings->ThrowMaxRange)))
		{
			return TakeActor(Nearest, TEXT("enemy within the Scout range"));
		}
		return IsValid(EnemyKeeper, Settings->ThrowMaxRange) && TakeActor(EnemyKeeper, TEXT("the enemy goalkeeper"));
	}
	case EWB_AIThrowTarget::Attack:
	{
		if (BallCarrier && !EnemyCarrier)
		{
			APawn* NearCarrier = UWB_FieldAIMeasureLibrary::FindNearestPawn(BallCarrier->GetActorLocation(), Opponents, Distance);
			if (IsValid(NearCarrier, Settings->ThrowMaxRange))
			{
				return TakeActor(NearCarrier, TEXT("1. enemy nearest to the carrier"));
			}
		}
		APawn* NearMe = UWB_FieldAIMeasureLibrary::FindNearestPawn(From, Opponents, Distance);
		if (IsValid(NearMe, Settings->ThrowMaxRange))
		{
			return TakeActor(NearMe, TEXT("2. enemy nearest to the thrower"));
		}
		// 3. The farthest enemy still in range with a clear line.
		APawn* Farthest = nullptr;
		double FarthestDistance = -1.0;
		for (APawn* Opponent : Opponents)
		{
			const double OpponentDistance = Opponent ? FVector::Dist2D(From, Opponent->GetActorLocation()) : -1.0;
			if (OpponentDistance > FarthestDistance && IsValid(Opponent, Settings->ThrowMaxRange))
			{
				Farthest = Opponent;
				FarthestDistance = OpponentDistance;
			}
		}
		if (Farthest)
		{
			return TakeActor(Farthest, TEXT("3. farthest enemy"));
		}
		if (IsValid(EnemyKeeper, FMath::Min(Settings->AttackThrowGoalkeeperRange, Settings->ThrowMaxRange)))
		{
			return TakeActor(EnemyKeeper, TEXT("4. enemy goalkeeper"));
		}
		const UWB_TeamGoalComponent* EnemyGoal = Bot.GetGoalToAttack();
		return TakeDirection(EnemyGoal ? From - EnemyGoal->GetAimLocation() : -Me->GetActorForwardVector(), TEXT("5. into the void, away from the enemy goal"));
	}
	case EWB_AIThrowTarget::DefenseDefault:
	default:
	{
		if (EnemyCarrier)
		{
			TArray<APawn*> Others = Opponents.FilterByPredicate([EnemyCarrier](const APawn* Pawn) { return Pawn != EnemyCarrier; });
			APawn* NearCarrier = UWB_FieldAIMeasureLibrary::FindNearestPawn(EnemyCarrier->GetActorLocation(), Others, Distance);
			return IsValid(NearCarrier, Settings->ThrowMaxRange) && TakeActor(NearCarrier, TEXT("enemy nearest to the enemy carrier"));
		}
		APawn* NearMe = UWB_FieldAIMeasureLibrary::FindNearestPawn(From, Opponents, Distance);
		return IsValid(NearMe, Settings->ThrowMaxRange) && TakeActor(NearMe, TEXT("enemy nearest to the thrower"));
	}
	}
}

EBTNodeResult::Type UBTTask_WBThrow::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const APawn* Me = Bot.GetPawn();
	if (!Blackboard || !Me || !Bot.GetPlayerStateComponent()->IsHoldingAnything())
	{
		return EBTNodeResult::Failed;
	}
	FVector Point = FVector::ZeroVector;
	AActor* Actor = nullptr;
	FString Label;
	const bool bThrow = PickTarget(OwnerComp, Bot, Point, Actor, Label);
	if (!bThrow)
	{
		// Drop: release without charge, straight ahead (technical aim point, the facing does not change).
		Point = Me->GetActorLocation() + Me->GetActorForwardVector() * 100.f;
		Label = TEXT("no valid target: drop");
	}
	Blackboard->SetValueAsVector(WBFieldKeys::ThrowPoint, Point);
	Blackboard->SetValueAsObject(WBFieldKeys::ThrowTarget, Actor);
	const EBTNodeResult::Type Result = Super::StartFieldTask(OwnerComp, Bot, Memory);
	if (!bThrow)
	{
		Memory.Value = 0.f;
	}
	if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
	{
		Debug->AddLogEntry(&Bot, EWB_AILogKind::Branch, FString::Printf(TEXT("Throw (%s): %s, charge %.0f %%"),
			*UEnum::GetDisplayValueAsText(Target).ToString(), *Label, Memory.Value * 100.f));
	}
	return Result;
}

void UBTTask_WBThrow::EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory)
{
	Super::EndFieldTask(OwnerComp, Bot, Memory);
	// Released: the reason of the throw is spent.
	if (Memory.Phase == 2)
	{
		if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
		{
			Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(EWB_ThrowContext::None));
			Blackboard->ClearValue(WBFieldKeys::ThrowTarget);
		}
	}
}

// ---- Pass ----

UBTTask_WBPass::UBTTask_WBPass()
{
	NodeName = TEXT("WB Pass");
	bNotifyTick = false;
	// Actor filter, as the Object keys of BB_FieldPlayer (base class Actor): a Pawn filter made the editor reset the key to None. The task casts to APawn.
	ReceiverKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBPass, ReceiverKey), AActor::StaticClass());
}

void UBTTask_WBPass::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(ReceiverKey, Asset);
}

EBTNodeResult::Type UBTTask_WBPass::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Receiver = Blackboard ? Cast<APawn>(Blackboard->GetValue<UBlackboardKeyType_Object>(ReceiverKey.GetSelectedKeyID())) : nullptr;
	if (!Receiver)
	{
		LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Pass: no receiver in the key %s"), *ReceiverKey.SelectedKeyName.ToString()));
		return EBTNodeResult::Failed;
	}
	if (!Bot.GetCommands()->RequestPass(Receiver))
	{
		LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Pass to %s refused by the pass command"), *Receiver->GetName()));
		return EBTNodeResult::Failed;
	}
	LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Pass to %s"), *Receiver->GetName()));
	return EBTNodeResult::Succeeded;
}

// ---- Feint ----

UBTTask_WBFeint::UBTTask_WBFeint()
{
	NodeName = TEXT("WB Feint");
	AvoidKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBFeint, AvoidKey), AActor::StaticClass());
}

void UBTTask_WBFeint::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(AvoidKey, Asset);
}

EBTNodeResult::Type UBTTask_WBFeint::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Enemy;
	const APawn* Me = Bot.GetPawn();
	if (!GetKeyLocation(OwnerComp, AvoidKey, Enemy))
	{
		return EBTNodeResult::Failed;
	}
	// Sideways to the enemy approach, on the side drawn from the stream of the bot (same seed, same feints).
	const FVector Approach = (Me->GetActorLocation() - Enemy).GetSafeNormal2D();
	UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
	const float Side = (Debug && Debug->RandomRange(&Bot, -1.f, 1.f) < 0.f) ? -1.f : 1.f;
	const FVector Direction = Approach.RotateAngleAxis(90.f * Side, FVector::UpVector);
	if (!Bot.GetCommands()->Feint(Direction))
	{
		return EBTNodeResult::Failed;
	}
	SetCommitted(OwnerComp, true);
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBFeint::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	// The feint is a state of its own: done once the character is Free again (technical start delay of a tenth of a second).
	if (Memory.Elapsed > 0.1f && StateIs(Bot, WBTags::Player_State_Free))
	{
		SetCommitted(OwnerComp, false);
		return EBTNodeResult::Succeeded;
	}
	return EBTNodeResult::InProgress;
}

// ---- Face ----

UBTTask_WBFace::UBTTask_WBFace()
{
	NodeName = TEXT("WB Face");
	TargetKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBFace, TargetKey));
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBFace, TargetKey), AActor::StaticClass());
}

void UBTTask_WBFace::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(TargetKey, Asset);
}

EBTNodeResult::Type UBTTask_WBFace::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Target;
	return GetKeyLocation(OwnerComp, TargetKey, Target) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

EBTNodeResult::Type UBTTask_WBFace::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	FVector Target;
	if (!GetKeyLocation(OwnerComp, TargetKey, Target))
	{
		return EBTNodeResult::Failed;
	}
	const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
	Bot.FieldStop();
	const float Left = Bot.FieldTurnToward(Target - Bot.GetPawn()->GetActorLocation(), DeltaSeconds);
	return Left <= (Profile ? Profile->ShootAimTolerance : 0.f) ? EBTNodeResult::Succeeded : EBTNodeResult::InProgress;
}

// ---- Finish committed action ----

UBTTask_WBFinishCommitted::UBTTask_WBFinishCommitted()
{
	NodeName = TEXT("WB Finish Committed Action");
}

EBTNodeResult::Type UBTTask_WBFinishCommitted::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBFinishCommitted::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	auto Done = [&]()
	{
		SetCommitted(OwnerComp, false);
		if (Blackboard)
		{
			Blackboard->ClearValue(WBFieldKeys::DashTarget);
		}
		return EBTNodeResult::Succeeded;
	};
	if (Memory.Phase == 1)
	{
		// Missed Dash (lot 9): stands still MissedDashReactionDelay before it evaluates its situation again.
		Bot.FieldStop();
		return Memory.Elapsed >= Memory.Value ? Done() : EBTNodeResult::InProgress;
	}
	if (!StateIs(Bot, WBTags::Player_State_Free) || Bot.IsChargingKick())
	{
		return EBTNodeResult::InProgress;
	}
	// A Dash on a player that did not knock it (neither Down nor Stunned): missed.
	const APawn* DashTarget = Blackboard ? Cast<APawn>(Blackboard->GetValueAsObject(WBFieldKeys::DashTarget)) : nullptr;
	const UWB_PlayerStateComponent* TargetState = DashTarget ? DashTarget->FindComponentByClass<UWB_PlayerStateComponent>() : nullptr;
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	if (TargetState && Settings && Settings->MissedDashReactionDelay > 0.f && !TargetState->IsInState(WBTags::Player_State_Down) && !TargetState->IsInState(WBTags::Player_State_Stunned))
	{
		LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Dash missed on %s: reacts in %.2f s"), *DashTarget->GetName(), Settings->MissedDashReactionDelay));
		Memory.Phase = 1;
		Memory.Value = Memory.Elapsed + Settings->MissedDashReactionDelay;
		return EBTNodeResult::InProgress;
	}
	return Done();
}

// ---- Situations (lot 4) ----

namespace
{
	bool ResolveSprint(const UBehaviorTreeComponent& OwnerComp, const AWB_SoccerAIController_Base& Bot, EWB_AIMoveSpeed Speed, FName SprintDistanceSetting, const FVector& Target)
	{
		bool bSprint = Speed == EWB_AIMoveSpeed::Sprint;
		const APawn* Me = Bot.GetPawn();
		if (Speed == EWB_AIMoveSpeed::SprintIfFar && Me)
		{
			float SprintDistance = 0.f;
			bSprint = WBFieldBT::ReadSetting(OwnerComp, SprintDistanceSetting, SprintDistance) && FVector::Dist2D(Me->GetActorLocation(), Target) > SprintDistance;
		}
		// No sprint before the energy is back to 100 % (game rule).
		return bSprint && Bot.GetCommands() && !Bot.GetCommands()->IsExhausted();
	}

	/** Location of the ball now (the actor the bot follows), else the BallLocation key. */
	bool GetBallLocation(const UBehaviorTreeComponent& OwnerComp, const AWB_SoccerAIController_Base& Bot, FVector& OutLocation)
	{
		if (const AActor* Ball = Bot.GetBall())
		{
			OutLocation = Ball->GetActorLocation();
			return true;
		}
		const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
		if (Blackboard && Blackboard->IsVectorValueSet(WBFieldKeys::BallLocation))
		{
			OutLocation = Blackboard->GetValueAsVector(WBFieldKeys::BallLocation);
			return true;
		}
		return false;
	}

	void FaceBall(const UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, float DeltaSeconds)
	{
		FVector Ball;
		const APawn* Me = Bot.GetPawn();
		if (Me && GetBallLocation(OwnerComp, Bot, Ball))
		{
			Bot.FieldTurnToward(Ball - Me->GetActorLocation(), DeltaSeconds);
		}
	}
}

// ---- Go To Ball ----

UBTTask_WBGoToBall::UBTTask_WBGoToBall()
{
	NodeName = TEXT("WB Go To Ball");
}

EBTNodeResult::Type UBTTask_WBGoToBall::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Ball;
	return GetBallLocation(OwnerComp, Bot, Ball) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

EBTNodeResult::Type UBTTask_WBGoToBall::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	UWB_PlayerCommandComponent* Commands = Bot.GetCommands();
	if (Commands->IsHoldingBall())
	{
		return EBTNodeResult::Succeeded;
	}
	FVector Ball;
	const APawn* Me = Bot.GetPawn();
	const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
	if (!Me || !Profile || !GetBallLocation(OwnerComp, Bot, Ball))
	{
		return EBTNodeResult::Failed;
	}
	const bool bSprint = ResolveSprint(OwnerComp, Bot, Speed, SprintDistanceSetting, Ball);
	const FVector ToBall = Ball - Me->GetActorLocation();
	if (ToBall.Size2D() <= Profile->GrabRange)
	{
		// Close: walk straight into the ball, the catch zone in front of the player takes it.
		Commands->SetSprinting(bSprint);
		Commands->MoveInWorldDirection(ToBall);
		return EBTNodeResult::InProgress;
	}
	Bot.FieldMoveTo(Ball, bSprint, 0.f);
	return EBTNodeResult::InProgress;
}

// ---- Kickoff Dash ----

UBTTask_WBKickoffDash::UBTTask_WBKickoffDash()
{
	NodeName = TEXT("WB Kickoff Dash");
	TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBKickoffDash, TargetKey), AActor::StaticClass());
}

void UBTTask_WBKickoffDash::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(TargetKey, Asset);
}

EBTNodeResult::Type UBTTask_WBKickoffDash::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Target;
	FVector Ball;
	const APawn* Me = Bot.GetPawn();
	if (!Me || !WBFieldBT::GetSettings(OwnerComp) || !GetKeyLocation(OwnerComp, TargetKey, Target) || !GetBallLocation(OwnerComp, Bot, Ball))
	{
		return EBTNodeResult::Failed;
	}
	// Side of the ball to go around: the side the bot already stands on; level with the axis, drawn from the stream of the bot.
	const FVector Axis = (Target - Ball).GetSafeNormal2D();
	const FVector Side = FVector(-Axis.Y, Axis.X, 0.f);
	const float Lateral = FVector::DotProduct(Me->GetActorLocation() - Ball, Side);
	UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
	if (FMath::Abs(Lateral) > KINDA_SMALL_NUMBER * 100.f)
	{
		Memory.Value = FMath::Sign(Lateral);
	}
	else
	{
		Memory.Value = (Debug && Debug->RandomRange(&Bot, -1.f, 1.f) < 0.f) ? -1.f : 1.f;
	}
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBKickoffDash::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	const APawn* Me = Bot.GetPawn();
	FVector Target;
	FVector Ball;
	if (!Settings || !Me || !GetKeyLocation(OwnerComp, TargetKey, Target) || !GetBallLocation(OwnerComp, Bot, Ball))
	{
		return EBTNodeResult::Failed;
	}
	if (Memory.Phase == 1)
	{
		// Dash fired: committed once it runs (the Committed action branch waits for its end).
		if (StateIs(Bot, WBTags::Player_State_Dashing))
		{
			SetCommitted(OwnerComp, true);
			return EBTNodeResult::Succeeded;
		}
		// The Dash never started (refused): technical time out of half a second.
		if (Memory.Elapsed - Memory.Value > 0.5f)
		{
			if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
			{
				Debug->AddLogEntry(&Bot, EWB_AILogKind::Branch, FString::Printf(TEXT("Kickoff Dash: the Dash did not start (state %s)"),
					*Bot.GetPlayerStateComponent()->CurrentState.ToString()));
			}
			return EBTNodeResult::Failed;
		}
		return EBTNodeResult::InProgress;
	}
	// Field frame of the duel: Axis from the ball to the opponent, Side toward the chosen side.
	const FVector MyLocation = Me->GetActorLocation();
	const FVector Axis = (Target - Ball).GetSafeNormal2D();
	const FVector Side = FVector(-Axis.Y, Axis.X, 0.f) * Memory.Value;
	const float Clearance = Settings->KickoffDashBallClearance;
	const FVector Relative = (MyLocation - Ball) * FVector(1.f, 1.f, 0.f);
	const float Along = FVector::DotProduct(Relative, Axis);
	const float Lateral = FVector::DotProduct(Relative, Side);

	// Opening: opponent within range, the bot level with the ball or past it, and the Dash line clear of the ball (unless the opponent is already on
	// the ball: the Dash is then a tackle).
	const FVector Flat(1.f, 1.f, 0.f);
	const float LineToBall = FMath::PointDistToSegment(Ball * Flat, MyLocation * Flat, Target * Flat);
	const bool bOpponentOnBall = FVector::Dist2D(Target, Ball) < FVector::Dist2D(MyLocation, Ball);

	if (Memory.Elapsed > Settings->KickoffDashMaxWait)
	{
		if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
		{
			Debug->AddLogEntry(&Bot, EWB_AILogKind::Branch, FString::Printf(
				TEXT("Kickoff Dash: no opening in time, gives up (opponent %.0f cm, range %.0f; along %.0f, lateral %.0f; line to ball %.0f; can Dash %s)"),
				FVector::Dist2D(MyLocation, Target), Settings->KickoffDashRange, Along, Lateral, LineToBall,
				Bot.GetPlayerStateComponent()->CanEnterState(WBTags::Player_State_Dashing) && !Bot.GetCommands()->IsExhausted() ? TEXT("yes") : TEXT("no")));
		}
		return EBTNodeResult::Failed;
	}
	if (FVector::Dist2D(MyLocation, Target) <= Settings->KickoffDashRange && Along >= -Clearance * 0.25f && (LineToBall >= Clearance * 0.75f || bOpponentOnBall)
		&& Bot.GetPlayerStateComponent()->CanEnterState(WBTags::Player_State_Dashing) && !Bot.GetCommands()->IsExhausted())
	{
		FireDash(OwnerComp, Bot, *Settings, Target);
		if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
		{
			Debug->AddLogEntry(&Bot, EWB_AILogKind::Branch, FString::Printf(TEXT("Kickoff Dash: fired (opponent %.0f cm, line to ball %.0f cm%s; state now %s)"),
				FVector::Dist2D(MyLocation, Target), LineToBall, bOpponentOnBall ? TEXT(", tackle") : TEXT(""),
				*Bot.GetPlayerStateComponent()->CurrentState.ToString()));
		}
		// The Dash state starts in the frame of the command and lasts a fraction of a second: confirm it at once.
		if (StateIs(Bot, WBTags::Player_State_Dashing))
		{
			SetCommitted(OwnerComp, true);
			return EBTNodeResult::Succeeded;
		}
		// The side is no longer needed: Value now keeps the time of the Dash command.
		Memory.Phase = 1;
		Memory.Value = Memory.Elapsed;
		return EBTNodeResult::InProgress;
	}

	// Walk around the ball: first sideways behind it, then up its side lane (Clearance away from the ball axis) toward the opponent, until the opponent
	// is within Dash range. Facing the opponent once there.
	const bool bBehindAndClose = Along < 0.f && Lateral < Clearance * 0.75f;
	FVector Spot = Ball - Axis * Clearance + Side * Clearance;
	if (!bBehindAndClose)
	{
		const float LaneAdvance = FMath::Max(0.f, FVector::Dist2D(Ball, Target) - Settings->KickoffDashRange * 0.8f);
		Spot = Ball + Side * Clearance + Axis * LaneAdvance;
	}
	if (Bot.FieldMoveTo(Spot, false) && !bBehindAndClose)
	{
		Bot.FieldTurnToward(Target - MyLocation, DeltaSeconds);
	}
	return EBTNodeResult::InProgress;
}

void UBTTask_WBKickoffDash::EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory)
{
	Super::EndFieldTask(OwnerComp, Bot, Memory);
	// Dash done or given up: the taker now sprints to the ball (no second Dash).
	if (Bot)
	{
		if (UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(*Bot))
		{
			Coordinator->NotifyKickoffDashDone(Bot->GetPawn());
		}
	}
}

// ---- Receive Pass ----

UBTTask_WBReceivePass::UBTTask_WBReceivePass()
{
	NodeName = TEXT("WB Receive Pass");
	bNoMaxDuration = true;
}

EBTNodeResult::Type UBTTask_WBReceivePass::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	return Blackboard && Blackboard->IsVectorValueSet(WBFieldKeys::PassReceivePoint) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

EBTNodeResult::Type UBTTask_WBReceivePass::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	UWB_PlayerCommandComponent* Commands = Bot.GetCommands();
	if (Commands->IsHoldingBall())
	{
		return EBTNodeResult::Succeeded;
	}
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
	ACharacter* Me = Bot.GetCharacter();
	if (!Blackboard || !Profile || !Me)
	{
		return EBTNodeResult::Failed;
	}
	FVector Ball;
	const bool bHasBall = GetBallLocation(OwnerComp, Bot, Ball);
	if (bHasBall && (Ball - Me->GetActorLocation()).Size2D() <= Profile->GrabRange)
	{
		// Close: walk straight into the ball (the catch is automatic).
		Commands->MoveInWorldDirection(Ball - Me->GetActorLocation());
		return EBTNodeResult::InProgress;
	}
	if (!Bot.FieldMoveTo(Blackboard->GetValueAsVector(WBFieldKeys::PassReceivePoint), false))
	{
		return EBTNodeResult::InProgress;
	}
	// At the reception point: in the enemy zone close to the goal, turn toward the shot (ReceiverShootOrientTime for a half turn), else face the ball.
	const FWB_FieldPlayerAISettings& Settings = Profile->FieldPlayer;
	const bool bEnemyZone = static_cast<EWB_FieldZone>(Blackboard->GetValueAsEnum(WBFieldKeys::MyZone)) == EWB_FieldZone::Enemy;
	const UWB_TeamGoalComponent* Goal = Bot.GetGoalToAttack();
	if (bEnemyZone && Goal && Blackboard->GetValueAsFloat(WBFieldKeys::GoalDist) <= Settings.ReceiverShootOrientDistance)
	{
		const float TargetYaw = (Goal->GetAimLocation() - Me->GetActorLocation()).Rotation().Yaw;
		const float Rate = 180.f / FMath::Max(Settings.ReceiverShootOrientTime, KINDA_SMALL_NUMBER);
		const float NewYaw = FMath::FixedTurn(Me->GetActorRotation().Yaw, TargetYaw, Rate * DeltaSeconds);
		Commands->SetFacingDirection(FRotator(0.f, NewYaw, 0.f).Vector());
	}
	else if (bHasBall)
	{
		Bot.FieldTurnToward(Ball - Me->GetActorLocation(), DeltaSeconds);
	}
	return EBTNodeResult::InProgress;
}

// ---- Field Spot ----

UBTTask_WBFieldSpot::UBTTask_WBFieldSpot()
{
	NodeName = TEXT("WB Field Spot");
}

void UBTTask_WBFieldSpot::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	bNoMaxDuration = bNoMaxDuration || bHold;
}

FString UBTTask_WBFieldSpot::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s -> %s, %s%s%s"), *TaskLabel, *UEnum::GetDisplayValueAsText(Spot).ToString(), *UEnum::GetDisplayValueAsText(Speed).ToString(),
		bHold ? TEXT(" (hold)") : TEXT(""), bFeintWhenPressed ? TEXT(", feints") : TEXT(""));
}

namespace
{
	/** Enemy carrier of the ball now (an opponent, the goalkeeper included). None when the ball is free or held by the team. */
	APawn* FindEnemyCarrier(const AWB_SoccerAIController_Base& Bot)
	{
		APawn* Carrier = Bot.FindBallCarrier();
		return (Carrier && Bot.IsOpponent(Carrier)) ? Carrier : nullptr;
	}

	/** Point of Location projected to its band (GetBandCenterPoint level with it). */
	FVector InBand(const AWB_FieldLayout& Layout, EWB_FieldBand Band, const FVector& Location)
	{
		return Band == EWB_FieldBand::None ? Location : Layout.GetBandCenterPoint(Band, Location);
	}
}

bool UBTTask_WBFieldSpot::ComputeSpot(const UBehaviorTreeComponent& OwnerComp, const AWB_SoccerAIController_Base& Bot, FVector& OutSpot, FWB_FieldTaskMemory* Memory) const
{
	const AWB_FieldLayout* Layout = AWB_FieldLayout::GetFieldLayout(&Bot);
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const APawn* Me = Bot.GetPawn();
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	if (!Layout || !Blackboard || !Me || !Settings)
	{
		return false;
	}
	const int32 Team = Bot.GetTeamIndex();
	const FVector MyLocation = Me->GetActorLocation();
	const EWB_FieldBand Band = static_cast<EWB_FieldBand>(Blackboard->GetValueAsEnum(WBFieldKeys::MyBand));
	const UWB_TeamGoalComponent* EnemyGoal = Bot.GetGoalToAttack();
	const UWB_TeamGoalComponent* OwnGoal = Bot.GetGoalToDefend();
	// Field direction toward the enemy goal, along the field axis (+1 or -1).
	const double MyAlong = Layout->ToField(MyLocation).X;
	const double EnemyGoalAlong = EnemyGoal ? Layout->ToField(EnemyGoal->GetAimLocation()).X : MyAlong;
	const double Forward = EnemyGoalAlong >= MyAlong ? 1.0 : -1.0;
	auto AtAlong = [&](double Along) { return Layout->FromField(FVector2D(Along, 0.0), MyLocation.Z); };

	switch (Spot)
	{
	case EWB_AIFieldSpot::TriangleCenter:
	{
		// Center of the enemy field players (the receivers of their goalkeeper).
		const UWB_TeamCoordinatorComponent* Enemies = UWB_TeamCoordinatorComponent::GetTeamCoordinator(&Bot, 1 - Team);
		FVector Sum = FVector::ZeroVector;
		int32 Count = 0;
		for (const FWB_FieldMemberState& State : Enemies ? Enemies->GetFieldMemberStates() : TArray<FWB_FieldMemberState>())
		{
			if (State.Member)
			{
				Sum += State.Member->GetActorLocation();
				++Count;
			}
		}
		if (Count == 0)
		{
			return false;
		}
		OutSpot = Sum / Count;
		OutSpot.Z = MyLocation.Z;
		return true;
	}
	case EWB_AIFieldSpot::Advance:
	{
		// CarrierAdvanceStep ahead in its band, never past the enemy goal.
		const double Along = Forward > 0.0 ? FMath::Min(MyAlong + Settings->CarrierAdvanceStep, EnemyGoalAlong) : FMath::Max(MyAlong - Settings->CarrierAdvanceStep, EnemyGoalAlong);
		OutSpot = InBand(*Layout, Band, AtAlong(Along));
		return true;
	}
	case EWB_AIFieldSpot::GoalApproach:
	case EWB_AIFieldSpot::CarrierWait:
	case EWB_AIFieldSpot::GoalLook:
	{
		if (!EnemyGoal)
		{
			return false;
		}
		const FVector Goal = EnemyGoal->GetAimLocation();
		const FVector Away = (MyLocation - Goal).GetSafeNormal2D();
		const float Distance = Spot == EWB_AIFieldSpot::GoalApproach ? Settings->FinishApproachDistance * 0.9f
			: (Spot == EWB_AIFieldSpot::CarrierWait ? Settings->FinishApproachDistance + Settings->CarrierWaitBackDistance : Settings->ScoutGoalCheckDistance * 0.8f);
		OutSpot = Goal + Away * Distance;
		OutSpot.Z = MyLocation.Z;
		return true;
	}
	case EWB_AIFieldSpot::SupportForward:
	{
		const AActor* Carrier = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::Carrier));
		if (!Carrier || Band == EWB_FieldBand::None)
		{
			return false;
		}
		const double CarrierAlong = Layout->ToField(Carrier->GetActorLocation()).X;
		const double Along = CarrierAlong + Forward * (Settings->SupportForwardMinDistance + Settings->SupportForwardMaxDistance) * 0.5;
		EWB_FieldBand SpotBand = Band;
		const EWB_FieldBand CarrierBand = Layout->GetBandAt(Carrier->GetActorLocation());
		const bool bOpposite = (Band == EWB_FieldBand::Upper && CarrierBand == EWB_FieldBand::Lower) || (Band == EWB_FieldBand::Lower && CarrierBand == EWB_FieldBand::Upper);
		if (bOpposite)
		{
			// Opposite band: enters the Center band to offer the pass when an enemy can intercept in its own band and no enemy holds the Center band.
			bool bEnemyInMyBand = false;
			bool bEnemyInCenter = false;
			if (const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(&Bot, Team))
			{
				TArray<APawn*> Members;
				TArray<APawn*> Opponents;
				Coordinator->GatherFieldPlayers(Members, Opponents);
				for (const APawn* Opponent : Opponents)
				{
					const EWB_FieldBand OpponentBand = Layout->GetBandAt(Opponent->GetActorLocation());
					bEnemyInMyBand |= OpponentBand == Band;
					bEnemyInCenter |= OpponentBand == EWB_FieldBand::Center;
				}
			}
			if (bEnemyInMyBand && !bEnemyInCenter)
			{
				SpotBand = EWB_FieldBand::Center;
			}
		}
		OutSpot = InBand(*Layout, SpotBand, AtAlong(Along));
		return true;
	}
	case EWB_AIFieldSpot::AwayFromEnemy:
	{
		const AActor* Enemy = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::NearestEnemy));
		if (!Enemy)
		{
			return false;
		}
		FVector Away = (MyLocation - Enemy->GetActorLocation()).GetSafeNormal2D();
		if (Away.IsNearlyZero())
		{
			Away = -Me->GetActorForwardVector();
		}
		// A little past the kept distance, so that the bot does not stop on the threshold.
		OutSpot = Enemy->GetActorLocation() + Away * Settings->KeepDistanceFromEnemy * 1.25f;
		OutSpot.Z = MyLocation.Z;
		return true;
	}
	case EWB_AIFieldSpot::PassSpot:
	{
		if (Band == EWB_FieldBand::None || !EnemyGoal)
		{
			return false;
		}
		// Slow measure: computed again once per SlowTimerInterval (cached in the task memory).
		if (Memory && Memory->Value2 > 0.f && Memory->Elapsed < Memory->Value2)
		{
			OutSpot = Memory->Point;
			return true;
		}
		const AActor* Carrier = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::Carrier));
		const int32 Count = FMath::Max(1, Settings->PassSpotCandidateCount);
		FVector Best = InBand(*Layout, Band, AtAlong(EnemyGoalAlong - Forward * Settings->PassSpotGoalDistanceMin));
		int32 BestScore = TNumericLimits<int32>::Min();
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Alpha = Count > 1 ? static_cast<float>(Index) / (Count - 1) : 0.5f;
			const double Distance = FMath::Lerp(Settings->PassSpotGoalDistanceMin, Settings->PassSpotGoalDistanceMax, Alpha);
			const FVector Candidate = InBand(*Layout, Band, AtAlong(EnemyGoalAlong - Forward * Distance));
			// Clear pass line from the carrier first, then the fewest blocked shot lines (blind spot of the goalkeeper).
			int32 Score = 0;
			if (Carrier)
			{
				TArray<AActor*> Ignore{ const_cast<APawn*>(Me), const_cast<AActor*>(Carrier) };
				Score += UWB_FieldAIMeasureLibrary::IsPassLineClear(Me, Carrier->GetActorLocation(), Candidate, Settings->PassLineBlockMinSizeRank, Ignore) ? 100 : 0;
			}
			TArray<FWB_AIRay> Lines;
			Score -= UWB_FieldAIMeasureLibrary::CountBlockedShotLines(Me, Candidate, EnemyGoal, Settings->ShotLineCount, Settings->PassLineBlockMinSizeRank, Me, Lines);
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = Candidate;
			}
		}
		OutSpot = Best;
		if (Memory)
		{
			Memory->Point = Best;
			Memory->Value2 = Memory->Elapsed + Settings->SlowTimerInterval;
		}
		return true;
	}
	case EWB_AIFieldSpot::BetweenCarrierAndGoal:
	{
		const APawn* Carrier = FindEnemyCarrier(Bot);
		const AActor* Ball = Bot.GetBall();
		if (!OwnGoal || (!Carrier && !Ball))
		{
			return false;
		}
		const FVector From = Carrier ? Carrier->GetActorLocation() : Ball->GetActorLocation();
		OutSpot = InBand(*Layout, Band, FMath::Lerp(From, OwnGoal->GetAimLocation(), Settings->NoTargetGoalShare));
		return true;
	}
	case EWB_AIFieldSpot::CutPass:
	{
		const APawn* Carrier = FindEnemyCarrier(Bot);
		const AActor* Target = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::ChaseTarget));
		if (!Carrier || !Target)
		{
			return false;
		}
		OutSpot = FMath::Lerp(Carrier->GetActorLocation(), Target->GetActorLocation(), Settings->CutPassTargetShare);
		OutSpot.Z = MyLocation.Z;
		return true;
	}
	case EWB_AIFieldSpot::ShieldWatch:
	{
		if (!OwnGoal)
		{
			return false;
		}
		const AActor* Ball = Bot.GetBall();
		FVector Direction = OwnGoal->GetFieldDirection();
		if (Ball)
		{
			const FVector ToBall = (Ball->GetActorLocation() - OwnGoal->GetAimLocation()).GetSafeNormal2D();
			if (FVector::DotProduct(ToBall, Direction) > 0.f)
			{
				Direction = ToBall;
			}
		}
		OutSpot = OwnGoal->GetAimLocation() + Direction * Settings->SentinelWatchDistance;
		OutSpot.Z = MyLocation.Z;
		return true;
	}
	default:
		break;
	}

	if (Band == EWB_FieldBand::None)
	{
		return false;
	}
	if (Spot == EWB_AIFieldSpot::OwnBand)
	{
		OutSpot = Layout->GetBandCenterPoint(Band, MyLocation);
		return true;
	}

	// Allied zone, in field coordinates: the own goal at its back, its far border toward the rest of the field.
	const UWB_TeamZoneComponent* Zone = Layout->GetTeamZone(Team);
	if (!Zone || !OwnGoal)
	{
		return false;
	}
	FVector2D AlongRange;
	FVector2D AcrossRange;
	Layout->GetZoneFieldRect(Zone, AlongRange, AcrossRange);
	const double GoalAlong = Layout->ToField(OwnGoal->GetAimLocation()).X;
	const double Away = (AlongRange.X + AlongRange.Y) * 0.5 >= GoalAlong ? 1.0 : -1.0;
	const double BorderAlong = (Away > 0.0 ? AlongRange.Y : AlongRange.X) - Away * Settings->ZoneBorderMargin;
	double Along = BorderAlong;

	if (Spot == EWB_AIFieldSpot::GoalkeeperTriangle)
	{
		// The bot holding the Center band is the reference: far from the goal, Upper and Lower stand nearer (point outward);
		// near the goal, they go as far as the allied zone allows (point toward the goal). The Center bot itself holds its spot.
		const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(&Bot, Team);
		const APawn* CenterBot = nullptr;
		for (const FWB_FieldMemberState& State : Coordinator ? Coordinator->GetFieldMemberStates() : TArray<FWB_FieldMemberState>())
		{
			if (State.AssignedBand == EWB_FieldBand::Center && State.Member)
			{
				CenterBot = State.Member;
			}
		}
		if (Band == EWB_FieldBand::Center || !CenterBot)
		{
			OutSpot = MyLocation;
			return true;
		}
		const double CenterDepth = FMath::Abs(Layout->ToField(CenterBot->GetActorLocation()).X - GoalAlong);
		const double ZoneDepth = FMath::Abs(BorderAlong - GoalAlong);
		if (CenterDepth > ZoneDepth * 0.5)
		{
			Along = GoalAlong + Away * FMath::Max(CenterDepth - Settings->GoalkeeperTriangleOffset, static_cast<double>(Settings->ZoneBorderMargin));
		}
	}
	OutSpot = Layout->GetBandCenterPoint(Band, Layout->FromField(FVector2D(Along, 0.0), MyLocation.Z));
	return true;
}

EBTNodeResult::Type UBTTask_WBFieldSpot::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Target;
	return ComputeSpot(OwnerComp, Bot, Target, &Memory) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

EBTNodeResult::Type UBTTask_WBFieldSpot::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	FVector Target;
	if (!ComputeSpot(OwnerComp, Bot, Target, &Memory))
	{
		return EBTNodeResult::Failed;
	}
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const APawn* Me = Bot.GetPawn();
	if (Blackboard)
	{
		Blackboard->SetValueAsVector(WBFieldKeys::TargetLocation, Target);
	}
	if (bFeintWhenPressed && Blackboard && Me)
	{
		// Carrier pressed from the front: feints sideways once the enemy in front is within FeintTriggerDistance (same command as the humans).
		const AActor* Enemy = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::NearestEnemy));
		const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
		if (Enemy && Settings)
		{
			const FVector ToEnemy = Enemy->GetActorLocation() - Me->GetActorLocation();
			const FVector Ahead = (Target - Me->GetActorLocation()).GetSafeNormal2D();
			if (ToEnemy.Size2D() <= Settings->FeintTriggerDistance && FVector::DotProduct(ToEnemy.GetSafeNormal2D(), Ahead) > 0.f)
			{
				UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
				const float Side = (Debug && Debug->RandomRange(&Bot, -1.f, 1.f) < 0.f) ? -1.f : 1.f;
				if (Bot.GetCommands()->Feint((-ToEnemy).GetSafeNormal2D().RotateAngleAxis(90.f * Side, FVector::UpVector)))
				{
					LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Feint: %s at %.0f cm in front"), *Enemy->GetName(), ToEnemy.Size2D()));
					// The Committed action branch waits for the end of the feint.
					SetCommitted(OwnerComp, true);
					return EBTNodeResult::InProgress;
				}
			}
		}
	}
	if (!Bot.FieldMoveTo(Target, ResolveSprint(OwnerComp, Bot, Speed, SprintDistanceSetting, Target)))
	{
		return EBTNodeResult::InProgress;
	}
	if (!bHold)
	{
		return EBTNodeResult::Succeeded;
	}
	if (Spot == EWB_AIFieldSpot::CarrierWait && Me)
	{
		// Waiting carrier: faces its allies coming into the enemy territory.
		const AActor* Ally = Blackboard ? Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::PassTarget)) : nullptr;
		const UWB_TeamGoalComponent* OwnGoal = Bot.GetGoalToDefend();
		const FVector Look = Ally ? Ally->GetActorLocation() : (OwnGoal ? OwnGoal->GetAimLocation() : Me->GetActorLocation() + Me->GetActorForwardVector());
		Bot.FieldTurnToward(Look - Me->GetActorLocation(), DeltaSeconds);
		return EBTNodeResult::InProgress;
	}
	FaceBall(OwnerComp, Bot, DeltaSeconds);
	return EBTNodeResult::InProgress;
}

// ---- Fetch Object (lots 7 and 8) ----

UBTTask_WBFetchObject::UBTTask_WBFetchObject()
{
	NodeName = TEXT("WB Fetch Object");
	ObjectKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBFetchObject, ObjectKey), AActor::StaticClass());
}

void UBTTask_WBFetchObject::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolveKey(ObjectKey, Asset);
}

FString UBTTask_WBFetchObject::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s -> %s, size %d to %d, then %s%s"), *TaskLabel, *UEnum::GetDisplayValueAsText(Source).ToString(), MinRank, MaxRank,
		*UEnum::GetDisplayValueAsText(ThrowContext).ToString(), bShieldCarry ? TEXT(" (shield carry)") : TEXT(""));
}

AActor* UBTTask_WBFetchObject::FindObject(const UBehaviorTreeComponent& OwnerComp, const AWB_SoccerAIController_Base& Bot) const
{
	const APawn* Me = Bot.GetPawn();
	if (!Me)
	{
		return nullptr;
	}
	if (Source == EWB_AIFetchSource::Key)
	{
		const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
		return Blackboard ? Cast<AActor>(Blackboard->GetValue<UBlackboardKeyType_Object>(ObjectKey.GetSelectedKeyID())) : nullptr;
	}
	float Radius = 0.f;
	if (!RadiusSetting.IsNone())
	{
		WBFieldBT::ReadSetting(OwnerComp, RadiusSetting, Radius);
	}
	FVector Center = Me->GetActorLocation();
	if (Source == EWB_AIFetchSource::NearEnemyGoal)
	{
		const UWB_TeamGoalComponent* EnemyGoal = Bot.GetGoalToAttack();
		if (!EnemyGoal)
		{
			return nullptr;
		}
		Center = EnemyGoal->GetAimLocation();
	}
	return Bot.FindSeenObject(MinRank, MaxRank, Center, Radius);
}

EBTNodeResult::Type UBTTask_WBFetchObject::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	const UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
	if (Bot.GetPlayerStateComponent()->IsHoldingAnything() || !Coordinator)
	{
		return EBTNodeResult::Failed;
	}
	// A search with no result a moment ago: not again before SearchRetryDelay.
	if (Source != EWB_AIFetchSource::Key && Coordinator->IsSearchBlocked(Bot.GetPawn()))
	{
		return EBTNodeResult::Failed;
	}
	Memory.Actor = FindObject(OwnerComp, Bot);
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBFetchObject::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Me = Bot.GetPawn();
	const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
	UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
	if (!Blackboard || !Me || !Profile || !Coordinator)
	{
		return EBTNodeResult::Failed;
	}
	if (Bot.GetPlayerStateComponent()->IsHoldingAnything())
	{
		if (Bot.GetCommands()->IsHoldingBall())
		{
			return EBTNodeResult::Failed;
		}
		AActor* Held = UWB_FieldAIMeasureLibrary::GetHeldObject(Me);
		Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(ThrowContext));
		if (Source == EWB_AIFetchSource::NearEnemyGoal)
		{
			// Clearing the enemy goal: the clear path throw goes away from the goal (out of the ray grid).
			if (const UWB_TeamGoalComponent* EnemyGoal = Bot.GetGoalToAttack())
			{
				Blackboard->SetValueAsVector(WBFieldKeys::TargetLocation, EnemyGoal->GetAimLocation());
			}
		}
		if (bShieldCarry)
		{
			Coordinator->SetCarryingShield(Me, true);
		}
		else
		{
			Blackboard->SetValueAsObject(WBFieldKeys::HeldObject, Held);
		}
		LogBranch(OwnerComp, Bot, FString::Printf(TEXT("%s: holds %s"), *(TaskLabel.IsEmpty() ? GetNodeName() : TaskLabel), Held ? *Held->GetName() : TEXT("an object")));
		return EBTNodeResult::Succeeded;
	}

	AActor* Object = Memory.Actor.Get();
	if (!Object || (Source != EWB_AIFetchSource::Key && Memory.Elapsed - Memory.Value > 1.f))
	{
		// Looked for again now and then (technical cadence of a second): the memory of seen objects changes as the bot looks around.
		Object = FindObject(OwnerComp, Bot);
		Memory.Actor = Object;
		Memory.Value = Memory.Elapsed;
	}
	if (!Object)
	{
		float SearchDuration = 0.f;
		if (SearchDurationSetting.IsNone() || !WBFieldBT::ReadSetting(OwnerComp, SearchDurationSetting, SearchDuration) || Memory.Elapsed > SearchDuration)
		{
			Coordinator->NotifySearchFailed(Me);
			if (bShieldCarry)
			{
				Coordinator->NotifySentinelSearchFailed(Me);
			}
			LogBranch(OwnerComp, Bot, FString::Printf(TEXT("%s: no object found"), *(TaskLabel.IsEmpty() ? GetNodeName() : TaskLabel)));
			return EBTNodeResult::Failed;
		}
		// Looks around (the sight fills the memory of seen objects): turns on the spot.
		Bot.FieldStop();
		Bot.FieldTurnToward(Me->GetActorForwardVector().RotateAngleAxis(60.f, FVector::UpVector), DeltaSeconds);
		return EBTNodeResult::InProgress;
	}

	// Go to the near side of the object, face it, grab (a new try every half second, technical cadence).
	FVector Origin;
	FVector Extent;
	Object->GetActorBounds(true, Origin, Extent);
	const FVector Closest = FBox(Origin - Extent, Origin + Extent).GetClosestPointTo(Me->GetActorLocation());
	const bool bSprint = !Bot.GetCommands()->IsExhausted() && FVector::Dist2D(Closest, Me->GetActorLocation()) > Profile->FieldPlayer.ChaseSprintDistance;
	if (Bot.FieldMoveTo(Closest, bSprint, Profile->GrabRange * 0.5f))
	{
		Bot.FieldTurnToward(Origin - Me->GetActorLocation(), DeltaSeconds);
		if (Memory.Phase == 0 || Memory.Elapsed - Memory.Value2 > 0.5f)
		{
			// Shield: marked as carried before the grab, so that the coordinator never sees the object "in hands" (BT_Lancer) in between.
			if (bShieldCarry)
			{
				Coordinator->SetCarryingShield(Me, true);
			}
			else
			{
				// Written before the grab: the coordinator may see the object "in hands" before this task does (BT_Lancer must read the right context).
				Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(ThrowContext));
			}
			Bot.GetCommands()->Grab();
			Memory.Phase = 1;
			Memory.Value2 = Memory.Elapsed;
		}
	}
	return EBTNodeResult::InProgress;
}

void UBTTask_WBFetchObject::EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory)
{
	// Not taken after all: no transport, no reason to throw.
	if (Bot && !Bot->GetPlayerStateComponent()->IsHoldingAnything())
	{
		if (bShieldCarry)
		{
			if (UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(*Bot))
			{
				Coordinator->SetCarryingShield(Bot->GetPawn(), false);
			}
		}
		else if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
		{
			Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(EWB_ThrowContext::None));
		}
	}
	Super::EndFieldTask(OwnerComp, Bot, Memory);
}

// ---- Place Shield (lot 8) ----

UBTTask_WBPlaceShield::UBTTask_WBPlaceShield()
{
	NodeName = TEXT("WB Place Shield");
}

EBTNodeResult::Type UBTTask_WBPlaceShield::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	const APawn* Me = Bot.GetPawn();
	AActor* Held = UWB_FieldAIMeasureLibrary::GetHeldObject(Me);
	if (!Held || !Bot.GetGoalToDefend())
	{
		return EBTNodeResult::Failed;
	}
	Memory.Actor = Held;
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBPlaceShield::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Me = Bot.GetPawn();
	const UWB_SoccerAIProfile* Profile = Bot.GetActiveProfile();
	AActor* Object = Memory.Actor.Get();
	UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
	if (!Blackboard || !Me || !Profile || !Coordinator)
	{
		return EBTNodeResult::Failed;
	}
	if (Memory.Phase == 1)
	{
		// Dropped: waits for the object to settle (ShieldSettleTime of the goalkeeper), facing it.
		Bot.FieldStop();
		if (Object)
		{
			Bot.FieldTurnToward(Object->GetActorLocation() - Me->GetActorLocation(), DeltaSeconds);
		}
		return Memory.Elapsed >= Memory.Value ? EBTNodeResult::Succeeded : EBTNodeResult::InProgress;
	}
	if (!Object || UWB_FieldAIMeasureLibrary::GetHeldObject(Me) != Object)
	{
		// Lost on the way (hit, dropped).
		return EBTNodeResult::Failed;
	}
	const FWB_FieldPlayerAISettings& Settings = Profile->FieldPlayer;
	if (Blackboard->GetValueAsFloat(WBFieldKeys::CarrierToOwnGoalDist) < Settings.SentinelInterruptDistance)
	{
		// Enemy carrier close to the goal: gets rid of the object. It becomes "in hands" for BT_Lancer (in view: charged throw, else drop).
		Coordinator->SetCarryingShield(Me, false);
		Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(EWB_ThrowContext::Sentinel));
		Blackboard->SetValueAsObject(WBFieldKeys::HeldObject, Object);
		LogBranch(OwnerComp, Bot, TEXT("Shield transport interrupted: enemy carrier close to the goal"));
		return EBTNodeResult::Failed;
	}
	if (Memory.Elapsed > Profile->ShieldTaskTimeout)
	{
		Bot.GetCommands()->Drop();
		LogBranch(OwnerComp, Bot, TEXT("Shield transport too long (ShieldTaskTimeout): drops the object"));
		return EBTNodeResult::Failed;
	}
	const FVector Target = Bot.GetShieldTargetFor(Object, Bot.GetSizeRankOf(Object));
	FVector Landing;
	if (Bot.PredictObjectLanding(Object, Landing) && FVector::Dist2D(Landing, Target) <= Profile->ShieldDropTolerance)
	{
		Bot.FieldStop();
		Bot.GetCommands()->Drop();
		Memory.Phase = 1;
		Memory.Value = Memory.Elapsed + Profile->ShieldSettleTime;
		LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Shield: %s dropped in front of the goal"), *Object->GetName()));
		return EBTNodeResult::InProgress;
	}
	// The object is carried in front: walk so that the object (not the bot) reaches the target.
	FVector HeldOrigin;
	FVector HeldExtent;
	Object->GetActorBounds(true, HeldOrigin, HeldExtent);
	const FVector Offset = (HeldOrigin - Me->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	if (Bot.FieldMoveTo(Target - Offset, false, Profile->ShieldDropTolerance * 0.5f))
	{
		// There, but the landing is not predicted: drop anyway.
		Bot.GetCommands()->Drop();
		Memory.Phase = 1;
		Memory.Value = Memory.Elapsed + Profile->ShieldSettleTime;
	}
	return EBTNodeResult::InProgress;
}

void UBTTask_WBPlaceShield::EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory)
{
	if (Bot)
	{
		if (UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(*Bot))
		{
			Coordinator->SetCarryingShield(Bot->GetPawn(), false);
		}
	}
	Super::EndFieldTask(OwnerComp, Bot, Memory);
}

// ---- Shoot (lot 6) ----

UBTTask_WBShoot::UBTTask_WBShoot()
{
	NodeName = TEXT("WB Shoot");
	TargetKey.SelectedKeyName = WBFieldKeys::ThrowPoint;
	ChargeMode = EWB_AIKickCharge::Setting;
	ChargeSetting = TEXT("ShotCharge");
	AimErrorSetting = TEXT("ShotAimError");
}

EBTNodeResult::Type UBTTask_WBShoot::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	const UWB_TeamGoalComponent* Goal = Bot.GetGoalToAttack();
	const APawn* Me = Bot.GetPawn();
	if (!Blackboard || !Settings || !Goal || !Me || !Bot.GetCommands()->IsHoldingBall())
	{
		return EBTNodeResult::Failed;
	}
	FVector Ball;
	const FVector From = GetBallLocation(OwnerComp, Bot, Ball) ? Ball : Me->GetActorLocation();
	TArray<FWB_AIRay> Lines;
	UWB_FieldAIMeasureLibrary::CountBlockedShotLines(Me, From, Goal, Settings->ShotLineCount, Settings->PassLineBlockMinSizeRank, Me, Lines);
	TArray<FVector> Free;
	for (const FWB_AIRay& Line : Lines)
	{
		if (!Line.bBlocked)
		{
			Free.Add(Line.End);
		}
	}
	FVector Aim = Goal->GetAimLocation();
	if (!Free.IsEmpty())
	{
		// One of the free lines, drawn from the stream of the bot (same seed, same shots).
		UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
		const int32 Index = Debug ? FMath::Clamp(FMath::FloorToInt(Debug->RandomRange(&Bot, 0.f, static_cast<float>(Free.Num()))), 0, Free.Num() - 1) : Free.Num() / 2;
		Aim = Free[Index];
	}
	else if (!Lines.IsEmpty())
	{
		Aim = Lines[Lines.Num() / 2].End;
	}
	Blackboard->SetValueAsVector(WBFieldKeys::ThrowPoint, Aim);
	LogBranch(OwnerComp, Bot, FString::Printf(TEXT("Shot: %d free line(s) of %d"), Free.Num(), Lines.Num()));
	return Super::StartFieldTask(OwnerComp, Bot, Memory);
}

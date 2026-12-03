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
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "TimerManager.h"
#include "Match/FieldLayout/WB_FieldLayout.h"
#include "Match/WB_TeamGoalComponent.h"
#include "Match/WB_TeamZoneComponent.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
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
	const EBTNodeResult::Type Result = TickFieldTask(OwnerComp, *Bot, Memory, DeltaSeconds);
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

EBTNodeResult::Type UBTTask_WBDashAt::StartFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory)
{
	FVector Target;
	const FWB_FieldPlayerAISettings* Settings = WBFieldBT::GetSettings(OwnerComp);
	UWB_PlayerStateComponent* State = Bot.GetPlayerStateComponent();
	if (!Settings || !GetKeyLocation(OwnerComp, TargetKey, Target) || !State->CanEnterState(WBTags::Player_State_Dashing))
	{
		return EBTNodeResult::Failed;
	}
	if (bWallDash)
	{
		UWB_TeamCoordinatorComponent* Coordinator = CoordinatorOf(Bot);
		if (!Coordinator || !Coordinator->RequestDestructionToken(Bot.GetPawn()))
		{
			return EBTNodeResult::Failed;
		}
		Memory.bHasToken = true;
	}
	FireDash(OwnerComp, Bot, *Settings, Target);
	// The Dash state starts in the frame of the command and lasts a fraction of a second: confirm it at once.
	if (StateIs(Bot, WBTags::Player_State_Dashing))
	{
		Memory.Phase = 1;
		SetCommitted(OwnerComp, true);
	}
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_WBDashAt::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	// Phase 0: waits for the Dash to start; phase 1: waits for it to end.
	const bool bDashing = StateIs(Bot, WBTags::Player_State_Dashing);
	if (Memory.Phase == 0)
	{
		if (bDashing)
		{
			// Committed only once the Dash runs: the Committed action branch then waits for its end (WB Finish Committed clears the key).
			Memory.Phase = 1;
			SetCommitted(OwnerComp, true);
			return EBTNodeResult::InProgress;
		}
		// The Dash never started (refused): technical time out of half a second.
		return Memory.Elapsed > 0.5f ? EBTNodeResult::Failed : EBTNodeResult::InProgress;
	}
	return bDashing ? EBTNodeResult::InProgress : EBTNodeResult::Succeeded;
}

void UBTTask_WBDashAt::EndFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base* Bot, FWB_FieldTaskMemory& Memory)
{
	if (Bot && bWallDash && Memory.Phase == 1)
	{
		// The wall still stands after the Dash: one more for the unbreakable memory of the team. The task may end before the Dash (Committed action).
		const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
		AActor* Wall = Blackboard ? Cast<AActor>(Blackboard->GetValue<UBlackboardKeyType_Object>(TargetKey.GetSelectedKeyID())) : nullptr;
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
	ReceiverKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_WBPass, ReceiverKey), APawn::StaticClass());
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
	return Receiver && Bot.GetCommands()->RequestPass(Receiver) ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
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
	if (StateIs(Bot, WBTags::Player_State_Free) && !Bot.IsChargingKick())
	{
		SetCommitted(OwnerComp, false);
		return EBTNodeResult::Succeeded;
	}
	return EBTNodeResult::InProgress;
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

bool UBTTask_WBFieldSpot::ComputeSpot(const UBehaviorTreeComponent& OwnerComp, const AWB_SoccerAIController_Base& Bot, FVector& OutSpot) const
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

	if (Spot == EWB_AIFieldSpot::TriangleCenter)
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
	const UWB_TeamGoalComponent* OwnGoal = Bot.GetGoalToDefend();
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
	return ComputeSpot(OwnerComp, Bot, Target) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

EBTNodeResult::Type UBTTask_WBFieldSpot::TickFieldTask(UBehaviorTreeComponent& OwnerComp, AWB_SoccerAIController_Base& Bot, FWB_FieldTaskMemory& Memory, float DeltaSeconds)
{
	FVector Target;
	if (!ComputeSpot(OwnerComp, Bot, Target))
	{
		return EBTNodeResult::Failed;
	}
	if (UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent())
	{
		Blackboard->SetValueAsVector(WBFieldKeys::TargetLocation, Target);
	}
	if (!Bot.FieldMoveTo(Target, ResolveSprint(OwnerComp, Bot, Speed, SprintDistanceSetting, Target)))
	{
		return EBTNodeResult::InProgress;
	}
	if (!bHold)
	{
		return EBTNodeResult::Succeeded;
	}
	FaceBall(OwnerComp, Bot, DeltaSeconds);
	return EBTNodeResult::InProgress;
}

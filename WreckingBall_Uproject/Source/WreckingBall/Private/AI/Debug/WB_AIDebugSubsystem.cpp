#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/Debug/WB_AIDebugTags.h"

#include "AI/FieldPlayer/BT/BTDecorator_WBDebugGate.h"
#include "AI/FieldPlayer/BT/WB_FieldBTNodes.h"
#include "AI/FieldPlayer/WB_FieldPlayerTypes.h"
#include "AI/Team/WB_TeamCoordinatorComponent.h"
#include "AI/WB_SoccerAIController_Base.h"
#include "AI/WB_SoccerAIProfile.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BehaviorTreeManager.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BTCompositeNode.h"
#include "AI/FieldPlayer/WB_FieldAIMeasureLibrary.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Player/State/WB_PlayerStateComponent.h"
#include "TimerManager.h"
#include "HAL/IConsoleManager.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Match/WB_TeamDefinitionData.h"
#include "Match/WB_TeamLibrary.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "AI/Debug/WB_AIDebugPreset.h"
#include "Tools/WB_ToolsStyleProfile.h"
#include "AI/Debug/WB_AIGodViewCamera.h"
#include "Ball/Dribble/WB_BallDribbleComponent.h"
#include "Ball/WB_BallPossessionSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/WB_CameraModeComponent.h"
#include "Camera/WB_CameraTags.h"
#include "Components/CapsuleComponent.h"
#include "Debug/WB_DebugTextSubsystem.h"
#include "Debug/WB_DebugTextTags.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "DrawDebugHelpers.h"
#include "Feedback/WB_FeedbackLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Match/FieldLayout/WB_FieldLayout.h"
#include "Match/WB_TeamZoneComponent.h"
#include "Player/Hit/WB_PlayerHitComponent.h"
#include "Player/Hit/WB_PlayerHitProfile.h"

// Defined in BTDecorator_WBDebugGate.cpp: state of one branch (conditions, status, reason), the same computation as the gate.
void WBAIDebug_BuildBranchState(const UBTDecorator_WBDebugGate& Gate, const UBTCompositeNode* Parent, int32 ChildIndex, const UBehaviorTreeComponent& OwnerComp,
	FWB_AIBranchState& OutState);

namespace
{
	int32 ScopePriority(EWB_AIGateScope Scope)
	{
		switch (Scope)
		{
		case EWB_AIGateScope::Bot:  return 2;
		case EWB_AIGateScope::Team: return 1;
		default:                    return 0;
		}
	}

	const TCHAR* ModeText(EWB_AIGateMode Mode)
	{
		switch (Mode)
		{
		case EWB_AIGateMode::Off:    return TEXT("Off");
		case EWB_AIGateMode::Forced: return TEXT("Forced");
		default:                     return TEXT("Auto");
		}
	}

	const TCHAR* KindText(EWB_AILogKind Kind)
	{
		switch (Kind)
		{
		case EWB_AILogKind::Role:  return TEXT("role");
		case EWB_AILogKind::Draw:  return TEXT("draw");
		case EWB_AILogKind::Debug: return TEXT("debug");
		default:                   return TEXT("branch");
		}
	}

	int32 TeamOfBot(const AController* Bot)
	{
		return Bot ? UWB_TeamLibrary::GetTeamOf(Bot->GetPawn()) : -1;
	}

	FString FormatTime(double Seconds)
	{
		const int32 Minutes = FMath::FloorToInt(Seconds / 60.0);
		return FString::Printf(TEXT("%02d:%04.1f"), Minutes, Seconds - Minutes * 60.0);
	}
}

UWB_AIDebugSubsystem* UWB_AIDebugSubsystem::GetAIDebug(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
}

bool UWB_AIDebugSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// ---- Bot data ----

UWB_AIDebugSubsystem::FBotData* UWB_AIDebugSubsystem::FindData(const AController* Bot)
{
	return Bot ? Bots.Find(MakeWeakObjectPtr(const_cast<AController*>(Bot))) : nullptr;
}

const UWB_AIDebugSubsystem::FBotData* UWB_AIDebugSubsystem::FindData(const AController* Bot) const
{
	return Bot ? Bots.Find(MakeWeakObjectPtr(const_cast<AController*>(Bot))) : nullptr;
}

UWB_AIDebugSubsystem::FBotData& UWB_AIDebugSubsystem::FindOrAddData(const AController* Bot)
{
	if (FBotData* Data = FindData(Bot))
	{
		return *Data;
	}
	FBotData& Data = Bots.Add(MakeWeakObjectPtr(const_cast<AController*>(Bot)));
	int32 Team = -1;
	int32 Place = -1;
	const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this);
	if (Roster && Bot && Roster->GetCharacterPlace(Bot->GetPawn(), Team, Place))
	{
		Data.StableId = Team * 16 + Place + 1;
	}
	else
	{
		Data.StableId = static_cast<int32>(GetTypeHash(GetNameSafe(Bot)) & 0xFFFF) + 1000;
	}
	SeedStream(Data);
	return Data;
}

void UWB_AIDebugSubsystem::SeedStream(FBotData& Data) const
{
	Data.Stream.Initialize(static_cast<int32>(HashCombine(GetTypeHash(Seed), GetTypeHash(Data.StableId))));
}

int32 UWB_AIDebugSubsystem::GetLogSize(const AController* Bot) const
{
	const AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	const UWB_SoccerAIProfile* Profile = SoccerBot ? SoccerBot->GetActiveProfile() : nullptr;
	if (!Profile)
	{
		// No silent fallback: without a profile the decision log stays empty and says why once.
		if (!bWarnedNoLogProfile)
		{
			bWarnedNoLogProfile = true;
			UE_LOG(LogTemp, Warning, TEXT("AI debug: %s has no Soccer AI Profile (DecisionLogSize): its decision log is not kept."), *GetNameSafe(Bot));
		}
		return 0;
	}
	return FMath::Max(1, Profile->FieldPlayer.DecisionLogSize);
}

// ---- Switches ----

bool UWB_AIDebugSubsystem::MatchesScope(const FWB_AIGateOverride& Override, const AController* Bot, int32 BotTeam) const
{
	switch (Override.Scope)
	{
	case EWB_AIGateScope::Bot:  return Bot && Override.Bot == Bot;
	case EWB_AIGateScope::Team: return BotTeam >= 0 && Override.TeamIndex == BotTeam;
	default:                    return true;
	}
}

EWB_AIGateMode UWB_AIDebugSubsystem::QueryGate(const FGameplayTag& Tag, const AController* Bot, float* OutForcedValue, int32* OutForcedResult) const
{
#if UE_BUILD_SHIPPING
	return EWB_AIGateMode::Auto;
#else
	if (Overrides.IsEmpty() || !Tag.IsValid())
	{
		return EWB_AIGateMode::Auto;
	}
	const int32 BotTeam = TeamOfBot(Bot);
	const FWB_AIGateOverride* Exact = nullptr;
	int32 ExactPriority = -1;
	int32 ParentOffPriority = -1;
	for (const FWB_AIGateOverride& Override : Overrides)
	{
		if (!MatchesScope(Override, Bot, BotTeam))
		{
			continue;
		}
		const int32 Priority = ScopePriority(Override.Scope);
		if (Override.Tag == Tag)
		{
			if (Priority > ExactPriority)
			{
				ExactPriority = Priority;
				Exact = &Override;
			}
		}
		else if (Override.Mode == EWB_AIGateMode::Off && Tag.MatchesTag(Override.Tag))
		{
			// A parent switched Off cuts its children.
			ParentOffPriority = FMath::Max(ParentOffPriority, Priority);
		}
	}
	if (ParentOffPriority >= 0 && ParentOffPriority >= ExactPriority)
	{
		return EWB_AIGateMode::Off;
	}
	if (!Exact)
	{
		return EWB_AIGateMode::Auto;
	}
	if (OutForcedValue)
	{
		*OutForcedValue = Exact->ForcedValue;
	}
	if (OutForcedResult)
	{
		*OutForcedResult = Exact->ForcedResult;
	}
	return Exact->Mode;
#endif
}

EWB_AIGateMode UWB_AIDebugSubsystem::GetGateMode(FGameplayTag Tag, const AController* Bot, float& OutForcedValue, int32& OutForcedResult) const
{
	OutForcedValue = 0.f;
	OutForcedResult = 0;
	return QueryGate(Tag, Bot, &OutForcedValue, &OutForcedResult);
}

void UWB_AIDebugSubsystem::SetGate(FGameplayTag Tag, EWB_AIGateMode Mode, EWB_AIGateScope Scope, AController* Bot, int32 TeamIndex, float ForcedValue, int32 ForcedResult)
{
	if (!Tag.IsValid())
	{
		return;
	}
	Overrides.RemoveAll([&](const FWB_AIGateOverride& Override)
	{
		return Override.Tag == Tag && Override.Scope == Scope
			&& (Scope != EWB_AIGateScope::Bot || Override.Bot == Bot)
			&& (Scope != EWB_AIGateScope::Team || Override.TeamIndex == TeamIndex);
	});
	if (Mode != EWB_AIGateMode::Auto)
	{
		FWB_AIGateOverride& Override = Overrides.AddDefaulted_GetRef();
		Override.Tag = Tag;
		Override.Mode = Mode;
		Override.Scope = Scope;
		Override.Bot = Scope == EWB_AIGateScope::Bot ? Bot : nullptr;
		Override.TeamIndex = Scope == EWB_AIGateScope::Team ? TeamIndex : -1;
		Override.ForcedValue = ForcedValue;
		Override.ForcedResult = ForcedResult;
	}

	const FString ScopeText = Scope == EWB_AIGateScope::Bot ? GetBotDisplayName(Bot)
		: (Scope == EWB_AIGateScope::Team ? FString::Printf(TEXT("team %d"), TeamIndex) : FString(TEXT("all bots")));
	const FString Text = FString::Printf(TEXT("%s: %s (%s)"), *Tag.ToString(), ModeText(Mode), *ScopeText);
	for (AController* FieldBot : GetFieldBots(-1))
	{
		if (Scope == EWB_AIGateScope::All || (Scope == EWB_AIGateScope::Team && TeamOfBot(FieldBot) == TeamIndex) || FieldBot == Bot)
		{
			AddLogEntry(FieldBot, EWB_AILogKind::Debug, Text);
		}
	}
	NotifyGateChanged(Tag);
}

void UWB_AIDebugSubsystem::ResetAllGates()
{
	if (Overrides.IsEmpty())
	{
		return;
	}
	Overrides.Reset();
	for (AController* FieldBot : GetFieldBots(-1))
	{
		AddLogEntry(FieldBot, EWB_AILogKind::Debug, TEXT("Every switch back to Auto"));
	}
	NotifyGateChanged(FGameplayTag());
}

void UWB_AIDebugSubsystem::NotifyGateChanged(const FGameplayTag& Tag)
{
	// The coordinators decide again (measures, draws, locks), then the trees start again from the root.
	for (int32 Team = 0; Team < 2; ++Team)
	{
		if (UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, Team))
		{
			for (AController* FieldBot : GetFieldBots(Team))
			{
				SetEvalTrigger(FieldBot, EWB_AIEvalTrigger::Debug);
			}
			Coordinator->UpdateFieldPlayers(EWB_AIEvalTrigger::Debug);
		}
	}
	for (AController* FieldBot : GetFieldBots(-1))
	{
		if (AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(FieldBot))
		{
			SoccerBot->RestartFieldTree();
		}
	}
	OnGateChanged.Broadcast(Tag);
}

// ---- Draws ----

int32 UWB_AIDebugSubsystem::DrawWeighted(AController* Bot, FGameplayTag Tag, const TArray<FString>& Options, const TArray<float>& Weights)
{
	if (Options.IsEmpty())
	{
		return 0;
	}
	FBotData& Data = FindOrAddData(Bot);
	int32 ForcedResult = 0;
	const EWB_AIGateMode Mode = QueryGate(Tag, Bot, nullptr, &ForcedResult);
	FWB_AIDrawRecord Record;
	Record.Tag = Tag;
	Record.Options = Options;
	Record.Weights = Weights;
	Record.GateMode = Mode;
	Record.Time = GetWorld()->GetTimeSeconds();
	if (Mode == EWB_AIGateMode::Off)
	{
		Record.ResultIndex = 0;
	}
	else if (Mode == EWB_AIGateMode::Forced)
	{
		Record.ResultIndex = FMath::Clamp(ForcedResult, 0, Options.Num() - 1);
	}
	else
	{
		float Total = 0.f;
		for (int32 Index = 0; Index < Options.Num(); ++Index)
		{
			Total += Weights.IsValidIndex(Index) ? FMath::Max(0.f, Weights[Index]) : 0.f;
		}
		Record.Rolled = Data.Stream.FRand();
		Record.ResultIndex = 0;
		if (Total > 0.f)
		{
			float Cumulated = 0.f;
			for (int32 Index = 0; Index < Options.Num(); ++Index)
			{
				Cumulated += (Weights.IsValidIndex(Index) ? FMath::Max(0.f, Weights[Index]) : 0.f) / Total;
				if (Record.Rolled < Cumulated)
				{
					Record.ResultIndex = Index;
					break;
				}
				Record.ResultIndex = Index;
			}
		}
	}
	Data.Draws.Add(Tag, Record);
	Data.LastDrawTag = Tag;

	FString WeightText;
	for (int32 Index = 0; Index < Weights.Num(); ++Index)
	{
		WeightText += (Index > 0 ? TEXT("/") : TEXT("")) + FString::SanitizeFloat(Weights[Index]);
	}
	const FString Rolled = Mode == EWB_AIGateMode::Auto ? FString::Printf(TEXT("%.2f"), Record.Rolled) : FString(ModeText(Mode));
	AddLogEntry(Bot, EWB_AILogKind::Draw, FString::Printf(TEXT("%s -> %s (%s, %s)"), *Tag.ToString(), *Options[Record.ResultIndex], *Rolled, *WeightText));
	return Record.ResultIndex;
}

float UWB_AIDebugSubsystem::RandomRange(AController* Bot, float Min, float Max)
{
	return FindOrAddData(Bot).Stream.FRandRange(Min, Max);
}

void UWB_AIDebugSubsystem::SetSeed(int32 NewSeed)
{
	Seed = NewSeed;
	for (TPair<TWeakObjectPtr<AController>, FBotData>& Pair : Bots)
	{
		SeedStream(Pair.Value);
		AddLogEntry(Pair.Key.Get(), EWB_AILogKind::Debug, FString::Printf(TEXT("Seed of the draws: %d"), Seed));
	}
}

// ---- Measures ----

void UWB_AIDebugSubsystem::RecordMeasure(const AController* Bot, const FGameplayTag& Tag, float Value, EWB_AIGateMode Mode, EWB_AIEvalTrigger Trigger)
{
#if !UE_BUILD_SHIPPING
	if (!Bot || !Tag.IsValid())
	{
		return;
	}
	FWB_AIMeasureRecord& Record = FindOrAddData(Bot).Measures.FindOrAdd(Tag);
	Record.Tag = Tag;
	Record.Value = Value;
	Record.GateMode = Mode;
	Record.Trigger = Trigger;
	Record.Time = GetWorld()->GetTimeSeconds();
#endif
}

float UWB_AIDebugSubsystem::GatedMeasure(const AController* Bot, const FGameplayTag& Tag, float NeutralValue, EWB_AIEvalTrigger Trigger, TFunctionRef<float()> Compute)
{
	float ForcedValue = 0.f;
	const EWB_AIGateMode Mode = QueryGate(Tag, Bot, &ForcedValue, nullptr);
	const float Value = Mode == EWB_AIGateMode::Off ? NeutralValue : (Mode == EWB_AIGateMode::Forced ? ForcedValue : Compute());
	RecordMeasure(Bot, Tag, Value, Mode, Trigger);
	return Value;
}

// ---- Field bots ----

void UWB_AIDebugSubsystem::RegisterFieldBot(AWB_SoccerAIController_Base* Bot, const UBehaviorTree* BehaviorTree)
{
	if (!Bot)
	{
		return;
	}
	FBotData& Data = FindOrAddData(Bot);
	Data.Snapshot = FWB_AIDecisionSnapshot();
	Data.DeepBranches.Reset();
	Data.MainTree = BehaviorTree;
	if (const UBTCompositeNode* Root = BehaviorTree ? BehaviorTree->RootNode.Get() : nullptr)
	{
		for (int32 Index = 0; Index < Root->Children.Num(); ++Index)
		{
			FWB_AIBranchState& Branch = Data.Snapshot.RootBranches.AddDefaulted_GetRef();
			if (const UBTDecorator_WBDebugGate* Gate = UBTDecorator_WBDebugGate::FindGate(Root, Index))
			{
				Branch.Tag = Gate->BranchTag;
				Branch.Label = Gate->BranchLabel;
			}
			else
			{
				Branch.Label = FString::Printf(TEXT("Branch %d (no gate)"), Index + 1);
			}
		}
	}
	ApplyPendingPresetTo(Bot);
	if (SoloBot.IsValid() && SoloBot.Get() != Bot)
	{
		SetBotMuted(Bot, true);
	}
	OnBotsChanged.Broadcast();
}

void UWB_AIDebugSubsystem::UnregisterFieldBot(AController* Bot)
{
	if (Bots.Remove(MakeWeakObjectPtr(Bot)) > 0)
	{
		if (SelectedBot.Get() == Bot)
		{
			SelectedBot.Reset();
			OnSelectionChanged.Broadcast(nullptr);
		}
		OnBotsChanged.Broadcast();
	}
}

TArray<AController*> UWB_AIDebugSubsystem::GetFieldBots(int32 TeamIndex) const
{
	TArray<TPair<int32, AController*>> Sorted;
	for (const TPair<TWeakObjectPtr<AController>, FBotData>& Pair : Bots)
	{
		AController* Bot = Pair.Key.Get();
		const AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
		if (!SoccerBot || !SoccerBot->IsUsingFieldPlayerTree())
		{
			continue;
		}
		if (TeamIndex < 0 || TeamOfBot(Bot) == TeamIndex)
		{
			Sorted.Add({ Pair.Value.StableId, Bot });
		}
	}
	Sorted.Sort([](const TPair<int32, AController*>& A, const TPair<int32, AController*>& B) { return A.Key < B.Key; });
	TArray<AController*> Result;
	for (const TPair<int32, AController*>& Entry : Sorted)
	{
		Result.Add(Entry.Value);
	}
	return Result;
}

TArray<AController*> UWB_AIDebugSubsystem::GetDebugBots(int32 TeamIndex) const
{
	TArray<AController*> Result = GetFieldBots(TeamIndex);
	TArray<AController*> Keepers;
	for (const TPair<TWeakObjectPtr<AController>, FBotData>& Pair : Bots)
	{
		AController* Bot = Pair.Key.Get();
		if (Pair.Value.bGoalkeeper && IsGoalkeeperBot(Bot) && (TeamIndex < 0 || TeamOfBot(Bot) == TeamIndex))
		{
			Keepers.Add(Bot);
		}
	}
	Keepers.Sort([](const AController& A, const AController& B) { return TeamOfBot(&A) < TeamOfBot(&B); });
	Result.Append(Keepers);
	return Result;
}

bool UWB_AIDebugSubsystem::IsGoalkeeperBot(const AController* Bot) const
{
	const AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	return SoccerBot && SoccerBot->GetPawn() && SoccerBot->IsGoalkeeping() && !SoccerBot->IsUsingFieldPlayerTree();
}

namespace
{
	/** Root branches of the goalkeeper brain, in the order of ChooseGoalkeeperIntent (its intent ladder in the AI Inspector). */
	const TCHAR* const GoalkeeperBranchLabels[] = {
		TEXT("Ball in hands: relaunch or clear"),
		TEXT("Threat: receive a pass"),
		TEXT("Threat P1: back to the post"),
		TEXT("Threat: claim the free ball"),
		TEXT("Threat P2 / P3: guard the goal"),
		TEXT("No threat: receive a pass"),
		TEXT("No threat: shield and support") };
	constexpr int32 GoalkeeperBranchCount = UE_ARRAY_COUNT(GoalkeeperBranchLabels);
	static_assert(GoalkeeperBranchCount == WBAITags::KeeperBranchCount, "Goalkeeper ladder and AI.Keeper.* tags out of step");
}

void UWB_AIDebugSubsystem::ReportGoalkeeper(AWB_SoccerAIController_Base* Bot)
{
#if !UE_BUILD_SHIPPING
	if (!Bot)
	{
		return;
	}
	FBotData* Data = FindData(Bot);
	if (!Data || !Data->bGoalkeeper)
	{
		FindOrAddData(Bot).bGoalkeeper = true;
		ApplyPendingPresetTo(Bot);
		if (SoloBot.IsValid() && SoloBot.Get() != Bot)
		{
			SetBotMuted(Bot, true);
		}
		OnBotsChanged.Broadcast();
		Data = FindData(Bot);
		if (!Data)
		{
			return;
		}
	}
	const int32 Root = Bot->GetKeeperRootBranch();
	const FString IntentName = UEnum::GetDisplayValueAsText(Bot->CurrentIntent).ToString();
	const FString Task = Bot->GetKeeperTaskName();
	// A switch moved (AI.Keeper.*): the ladder shows it at once.
	bool bGatesChanged = Data->Snapshot.RootBranches.Num() != GoalkeeperBranchCount;
	for (int32 Index = 0; Index < GoalkeeperBranchCount && !bGatesChanged; ++Index)
	{
		bGatesChanged = Data->Snapshot.RootBranches[Index].GateMode != QueryGate(WBAITags::KeeperBranch(Index), Bot);
	}
	if (bGatesChanged || Root != Data->GoalkeeperRoot || IntentName != Data->Snapshot.ActiveTask || Task != Data->GoalkeeperTask)
	{
		Data->GoalkeeperRoot = Root;
		Data->GoalkeeperTask = Task;
		BuildGoalkeeperSnapshot(Bot, *Data, Root);
		const FString TaskText = Root == GoalkeeperBranchCount - 1 ? FString::Printf(TEXT(" (task %s)"), *Task) : FString();
		const FString ForcedText = Bot->IsKeeperRootForced() ? TEXT(" [forced]") : TEXT("");
		AddLogEntry(Bot, EWB_AILogKind::Branch, FString::Printf(TEXT("%s > %s%s%s"), *Data->Snapshot.ActiveChain, *IntentName, *TaskText, *ForcedText));
		OnDecisionChanged.Broadcast(Bot);
	}
	// Step: one decision taken, the goalkeeper is paused again.
	if (FBotData* After = FindData(Bot))
	{
		PauseAfterStep(Bot, *After);
	}
#endif
}

void UWB_AIDebugSubsystem::BuildGoalkeeperSnapshot(AWB_SoccerAIController_Base* Bot, FBotData& Data, int32 Root) const
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	const bool bThreat = Bot->IsGoalThreatened();
	FWB_AIDecisionSnapshot& Snapshot = Data.Snapshot;
	Snapshot.RootBranches.Reset();
	Snapshot.ActivePath.Reset();
	// Why a branch before the active one did not run, and why the active one runs.
	const TCHAR* const FalseReasons[] = { TEXT("no ball in hands"), TEXT("no pass coming"), TEXT("at its post"), TEXT("no free ball in its zone"),
		TEXT("a branch before it won"), TEXT("no pass coming"), TEXT("a branch before it won") };
	const TCHAR* const ActiveReasons[] = { TEXT("holds the ball"), TEXT("a pass is coming"), TEXT("out of its post"), TEXT("free ball in its zone"),
		TEXT("guards the goal"), TEXT("a pass is coming"), TEXT("shield") };
	// No branch could run: every branch is read as passed over.
	const int32 Last = Root == INDEX_NONE ? GoalkeeperBranchCount : Root;
	const bool bForced = Bot->IsKeeperRootForced();
	for (int32 Index = 0; Index < GoalkeeperBranchCount; ++Index)
	{
		FWB_AIBranchState& Branch = Snapshot.RootBranches.AddDefaulted_GetRef();
		Branch.Label = GoalkeeperBranchLabels[Index];
		Branch.Tag = WBAITags::KeeperBranch(Index);
		Branch.GateMode = QueryGate(Branch.Tag, Bot);
		Branch.EvalTime = Now;
		const bool bThreatBranch = Index >= 1 && Index <= 4;
		FWB_AIConditionReport& Condition = Branch.Conditions.AddDefaulted_GetRef();
		Condition.Label = Index == 0 ? TEXT("Holds the ball") : TEXT("Goal threatened");
		Condition.ExpectedValue = (Index == 0 || bThreatBranch) ? TEXT("yes") : TEXT("no");
		Condition.ReadValue = Index == 0 ? (Root == 0 ? TEXT("yes") : TEXT("no")) : (bThreat ? TEXT("yes") : TEXT("no"));
		Condition.bPassed = Condition.ReadValue == Condition.ExpectedValue;
		if (Index == Root)
		{
			Branch.Status = EWB_AIBranchStatus::Active;
			Branch.Reason = Index == GoalkeeperBranchCount - 1
				? FString::Printf(TEXT("shield %d %%%s"), FMath::RoundToInt(Bot->GetShieldCoverage() * 100.f), Bot->IsShieldCertified() ? TEXT(" (certified)") : TEXT(""))
				: FString(ActiveReasons[Index]);
			if (bForced)
			{
				Branch.Reason = FString::Printf(TEXT("forced: %s"), *Branch.Reason);
			}
		}
		else if (Branch.GateMode == EWB_AIGateMode::Off)
		{
			Branch.Status = EWB_AIBranchStatus::Cut;
			Branch.Reason = TEXT("switched off");
		}
		else if (bForced)
		{
			Branch.Status = EWB_AIBranchStatus::ConditionFalse;
			Branch.Reason = TEXT("a forced branch won");
		}
		else if (Index < Last)
		{
			Branch.Status = EWB_AIBranchStatus::ConditionFalse;
			Branch.Reason = (bThreatBranch && !bThreat) ? TEXT("no threat") : FalseReasons[Index];
		}
		else
		{
			Branch.Status = EWB_AIBranchStatus::NotEvaluated;
		}
	}
	if (Root == GoalkeeperBranchCount - 1)
	{
		FWB_AIBranchState& Step = Snapshot.ActivePath.AddDefaulted_GetRef();
		Step.Label = FString::Printf(TEXT("Task %s"), *Data.GoalkeeperTask);
		Step.Status = EWB_AIBranchStatus::Active;
		Step.Depth = 1;
		Step.EvalTime = Now;
	}
	Snapshot.ActiveChain = Root == INDEX_NONE ? FString(TEXT("Goalkeeper > no branch can run")) : FString::Printf(TEXT("Goalkeeper > %s"), GoalkeeperBranchLabels[Root]);
	Snapshot.ActiveTask = UEnum::GetDisplayValueAsText(Bot->CurrentIntent).ToString();
	Snapshot.Trigger = EWB_AIEvalTrigger::Event;
	Snapshot.EvalTime = Now;
}

APawn* UWB_AIDebugSubsystem::GetHumanPlayerPawn(int32 PlayerNumber) const
{
	APlayerController* PlayerController = PlayerNumber >= 1 ? UGameplayStatics::GetPlayerController(this, PlayerNumber - 1) : nullptr;
	APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	// A player of the match: a character of a team (not a spectator or a free camera).
	return Pawn && UWB_TeamLibrary::GetTeamOf(Pawn) >= 0 ? Pawn : nullptr;
}

FString UWB_AIDebugSubsystem::GetBotDisplayName(const AController* Bot) const
{
	const APawn* Pawn = Bot ? Bot->GetPawn() : nullptr;
	if (!Pawn)
	{
		return GetNameSafe(Bot);
	}
	FString TeamName = FString::Printf(TEXT("Team %d"), TeamOfBot(Bot));
	FWB_TeamDefinition Definition;
	if (UWB_TeamLibrary::GetTeamDefinition(Pawn, TeamOfBot(Bot), Definition) && !Definition.DisplayName.IsEmpty())
	{
		TeamName = Definition.DisplayName.ToString();
	}
	FString PlaceName = Pawn->GetName();
	if (const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this))
	{
		const FString Place = Roster->GetCharacterPlaceTag(Pawn).ToString();
		if (!Place.IsEmpty() && !Place.Split(TEXT("."), nullptr, &PlaceName, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
		{
			PlaceName = Place;
		}
	}
	return FString::Printf(TEXT("%s %s"), *TeamName, *PlaceName);
}

AController* UWB_AIDebugSubsystem::FindBotByName(const FString& Name) const
{
	const FString Wanted = Name.Replace(TEXT(" "), TEXT(""));
	for (AController* Bot : GetDebugBots(-1))
	{
		if (GetBotDisplayName(Bot).Replace(TEXT(" "), TEXT("")).Equals(Wanted, ESearchCase::IgnoreCase)
			|| Bot->GetName().Equals(Wanted, ESearchCase::IgnoreCase)
			|| (Bot->GetPawn() && Bot->GetPawn()->GetName().Equals(Wanted, ESearchCase::IgnoreCase)))
		{
			return Bot;
		}
	}
	return nullptr;
}

// ---- Snapshot ----

void UWB_AIDebugSubsystem::ReportBranch(AController* Bot, const FWB_AIBranchState& State, int32 RootIndex)
{
	FBotData* Data = FindData(Bot);
	if (!Data)
	{
		return;
	}
	Data->Snapshot.Trigger = Data->PendingTrigger;
	Data->Snapshot.EvalTime = State.EvalTime;
	if (RootIndex >= 0 && Data->Snapshot.RootBranches.IsValidIndex(RootIndex) && Data->Snapshot.RootBranches[RootIndex].Tag == State.Tag)
	{
		Data->Snapshot.RootBranches[RootIndex] = State;
	}
	else
	{
		Data->DeepBranches.Add(State.Tag, State);
	}
}

void UWB_AIDebugSubsystem::ReportActiveTask(AController* Bot, const UBTNode* TaskNode)
{
	FBotData* Data = FindData(Bot);
	if (!Data || !TaskNode)
	{
		return;
	}
	// Chain of the gates from the task up to the root of its tree.
	TArray<const UBTDecorator_WBDebugGate*> Gates;
	int32 RootIndex = INDEX_NONE;
	const UBTNode* Node = TaskNode;
	while (const UBTCompositeNode* Parent = Node->GetParentNode())
	{
		const int32 ChildIndex = Parent->GetChildIndex(*Node);
		if (const UBTDecorator_WBDebugGate* Gate = UBTDecorator_WBDebugGate::FindGate(Parent, ChildIndex))
		{
			Gates.Insert(Gate, 0);
		}
		if (!Parent->GetParentNode())
		{
			RootIndex = ChildIndex;
		}
		Node = Parent;
	}
	const bool bMainTree = TaskNode->GetTreeAsset() == Data->MainTree.Get();

	TArray<FString> Labels;
	TArray<FWB_AIBranchState> Path;
	if (!bMainTree)
	{
		// Task of a sub-tree (BT_Lancer, Run Behavior): the active root branch of the main tree comes first.
		RootIndex = INDEX_NONE;
		double LatestTime = -1.0;
		for (int32 Index = 0; Index < Data->Snapshot.RootBranches.Num(); ++Index)
		{
			const FWB_AIBranchState& Branch = Data->Snapshot.RootBranches[Index];
			if (Branch.Status == EWB_AIBranchStatus::Active && Branch.EvalTime >= LatestTime)
			{
				LatestTime = Branch.EvalTime;
				RootIndex = Index;
			}
		}
		if (Data->Snapshot.RootBranches.IsValidIndex(RootIndex))
		{
			Labels.Add(Data->Snapshot.RootBranches[RootIndex].Label);
		}
	}
	for (const UBTDecorator_WBDebugGate* Gate : Gates)
	{
		Labels.Add(Gate->BranchLabel.IsEmpty() ? Gate->BranchTag.ToString() : Gate->BranchLabel);
		if (const FWB_AIBranchState* Deep = Data->DeepBranches.Find(Gate->BranchTag))
		{
			Path.Add(*Deep);
		}
	}
	const UBTTask_WBBase* FieldTask = Cast<UBTTask_WBBase>(TaskNode);
	const FString TaskName = (FieldTask && !FieldTask->TaskLabel.IsEmpty()) ? FieldTask->TaskLabel : TaskNode->GetNodeName();

	// Root branches, measured again now: an observer abort does not evaluate the branch again in the tree, its last state would be stale.
	// Before the active one: its real state (true conditions there mean no child could run). After it: not evaluated, with the values read now.
	const AAIController* AIBot = Cast<AAIController>(Bot);
	const UBehaviorTreeComponent* TreeComp = AIBot ? Cast<UBehaviorTreeComponent>(AIBot->GetBrainComponent()) : nullptr;
	// The template the tree runs on (loaded by the BT manager): the nodes of the asset itself are never initialized (keys unresolved).
	UBehaviorTree* MainTree = const_cast<UBehaviorTree*>(Data->MainTree.Get());
	UBTCompositeNode* Root = nullptr;
	uint16 InstanceMemorySize = 0;
	if (UBehaviorTreeManager* TreeManager = MainTree ? UBehaviorTreeManager::GetCurrent(GetWorld()) : nullptr)
	{
		TreeManager->LoadTree(*MainTree, Root, InstanceMemorySize);
	}
	for (int32 Index = 0; Index < Data->Snapshot.RootBranches.Num(); ++Index)
	{
		FWB_AIBranchState& Branch = Data->Snapshot.RootBranches[Index];
		const UBTDecorator_WBDebugGate* Gate = Root ? UBTDecorator_WBDebugGate::FindGate(Root, Index) : nullptr;
		if (Gate && TreeComp && Index != RootIndex)
		{
			WBAIDebug_BuildBranchState(*Gate, Root, Index, *TreeComp, Branch);
		}
		if (Index == RootIndex)
		{
			Branch.Status = EWB_AIBranchStatus::Active;
		}
		else if (RootIndex != INDEX_NONE && Index > RootIndex)
		{
			Branch.Status = Branch.Status == EWB_AIBranchStatus::Cut ? EWB_AIBranchStatus::Cut : EWB_AIBranchStatus::NotEvaluated;
			if (Branch.Status == EWB_AIBranchStatus::NotEvaluated)
			{
				Branch.Reason = TEXT("Not evaluated (a branch before it runs)");
			}
		}
		else if (Branch.Status == EWB_AIBranchStatus::Active)
		{
			Branch.Status = EWB_AIBranchStatus::ConditionFalse;
			Branch.Reason = TEXT("Conditions true, but no child could run");
		}
	}

	const FString Chain = FString::Join(Labels, TEXT(" > "));
	const bool bChanged = Chain != Data->Snapshot.ActiveChain || TaskName != Data->Snapshot.ActiveTask;
	Data->Snapshot.ActiveChain = Chain;
	Data->Snapshot.ActiveTask = TaskName;
	Data->Snapshot.ActivePath = MoveTemp(Path);
	if (bChanged)
	{
		const FString Reason = Data->Snapshot.RootBranches.IsValidIndex(RootIndex) ? Data->Snapshot.RootBranches[RootIndex].Reason : FString();
		AddLogEntry(Bot, EWB_AILogKind::Branch, FString::Printf(TEXT("%s > %s%s"), *Chain, *TaskName, Reason.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (%s)"), *Reason)));
		OnDecisionChanged.Broadcast(Bot);
	}

	// Step: one decision taken, the bot is paused again.
	PauseAfterStep(Bot, *Data);
}

void UWB_AIDebugSubsystem::PauseAfterStep(AController* Bot, FBotData& Data)
{
	if (!Data.bStepPending)
	{
		return;
	}
	Data.bStepPending = false;
	if (AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot))
	{
		SoccerBot->SetDebugPaused(true);
	}
	Data.bPaused = true;
	OnBotPauseChanged.Broadcast(Bot, true);
}

void UWB_AIDebugSubsystem::SetEvalTrigger(const AController* Bot, EWB_AIEvalTrigger Trigger)
{
	if (FBotData* Data = FindData(Bot))
	{
		Data->PendingTrigger = Trigger;
	}
}

FWB_AIDecisionSnapshot UWB_AIDebugSubsystem::GetBotSnapshot(const AController* Bot) const
{
	const FBotData* Data = FindData(Bot);
	return Data ? Data->Snapshot : FWB_AIDecisionSnapshot();
}

TArray<FWB_AIMeasureRecord> UWB_AIDebugSubsystem::GetBotMeasures(const AController* Bot) const
{
	TArray<FWB_AIMeasureRecord> Result;
	if (const FBotData* Data = FindData(Bot))
	{
		Data->Measures.GenerateValueArray(Result);
		Result.Sort([](const FWB_AIMeasureRecord& A, const FWB_AIMeasureRecord& B) { return A.Tag.ToString() < B.Tag.ToString(); });
	}
	return Result;
}

bool UWB_AIDebugSubsystem::GetBotLastDraw(const AController* Bot, FWB_AIDrawRecord& OutDraw) const
{
	const FBotData* Data = FindData(Bot);
	const FWB_AIDrawRecord* Draw = Data ? Data->Draws.Find(Data->LastDrawTag) : nullptr;
	if (!Draw)
	{
		return false;
	}
	OutDraw = *Draw;
	return true;
}

FWB_AIBotCard UWB_AIDebugSubsystem::GetBotCard(AController* Bot) const
{
	FWB_AIBotCard Card;
	Card.Bot = Bot;
	Card.Pawn = Bot ? Bot->GetPawn() : nullptr;
	Card.DisplayName = GetBotDisplayName(Bot);
	Card.TeamIndex = TeamOfBot(Bot);
	Card.bPaused = IsBotPaused(Bot);
	Card.bMuted = IsBotMuted(Bot);
	Card.bSolo = Bot && SoloBot.Get() == Bot;
	const AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	if (const UWB_PlayerCommandComponent* Commands = SoccerBot ? SoccerBot->GetCommands() : nullptr)
	{
		Card.Energy = Commands->GetEnergyPercent();
		Card.bSprintAllowed = !Commands->IsExhausted();
	}
	if (SoccerBot && IsGoalkeeperBot(Bot))
	{
		// Goalkeeper bot: its intent brain, no band nor coordinator task.
		Card.bGoalkeeper = true;
		Card.GoalkeeperIntent = UEnum::GetDisplayValueAsText(SoccerBot->CurrentIntent).ToString();
		Card.KeeperTask = SoccerBot->GetKeeperTaskName();
		Card.bThreat = SoccerBot->IsGoalThreatened();
		Card.ShieldCoverage = SoccerBot->GetShieldCoverage();
		Card.bShieldCertified = SoccerBot->IsShieldCertified();
		Card.Task = TEXT("Goalkeeper");
		Card.Mode = Card.bThreat ? TEXT("Threat") : TEXT("No threat");
		return Card;
	}
	const UBlackboardComponent* Blackboard = Bot ? Bot->FindComponentByClass<UBlackboardComponent>() : nullptr;
	const bool bCarrier = Blackboard && Blackboard->GetValueAsBool(WBFieldKeys::IsCarrier);
	const bool bTeamHasBall = Blackboard && Blackboard->GetValueAsBool(WBFieldKeys::TeamHasBall);
	Card.Mode = bTeamHasBall ? TEXT("Offensive") : TEXT("Defensive");
	if (Blackboard)
	{
		const EWB_ThrowContext Context = static_cast<EWB_ThrowContext>(Blackboard->GetValueAsEnum(WBFieldKeys::ThrowContext));
		Card.ThrowContext = Context == EWB_ThrowContext::None ? FString(TEXT("-")) : StaticEnum<EWB_ThrowContext>()->GetNameStringByValue(static_cast<int64>(Context));
	}
	if (const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, Card.TeamIndex))
	{
		FWB_FieldMemberState State;
		if (Coordinator->GetFieldMemberState(Card.Pawn, State))
		{
			Card.Band = State.AssignedBand;
			Card.Zone = State.Zone;
			Card.Target = State.ChaseTarget;
			Card.TargetDistance = (State.ChaseTarget && Card.Pawn) ? static_cast<float>(FVector::Dist2D(State.ChaseTarget->GetActorLocation(), Card.Pawn->GetActorLocation())) : 0.f;
			if (bCarrier)
			{
				Card.Task = TEXT("Carrier");
			}
			else if (bTeamHasBall && State.OffensiveTask != EWB_OffensiveTask::None)
			{
				Card.Task = State.OffensiveTask == EWB_OffensiveTask::Scout ? TEXT("Scout") : TEXT("Support");
			}
			else if (!bTeamHasBall && State.DefensiveTask != EWB_DefensiveTask::None)
			{
				Card.Task = State.DefensiveTask == EWB_DefensiveTask::Sentinel ? TEXT("Sentinel") : TEXT("Blocker");
			}
			else
			{
				Card.Task = TEXT("-");
			}
		}
		Card.TeamTokensUsed = Coordinator->GetTokenHolders().Num();
		Card.TeamTokensMax = Coordinator->GetDestructionTokensMax();
	}
	return Card;
}

FWB_AITeamInfo UWB_AIDebugSubsystem::GetTeamInfo(int32 TeamIndex) const
{
	FWB_AITeamInfo Info;
	Info.TeamIndex = TeamIndex;
	if (const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, TeamIndex))
	{
		for (APawn* Holder : Coordinator->GetTokenHolders())
		{
			Info.TokenHolders.Add(Holder);
		}
		Info.TokensMax = Coordinator->GetDestructionTokensMax();
		for (AActor* Wall : Coordinator->GetUnbreakableWalls())
		{
			Info.UnbreakableWalls.Add(Wall);
		}
	}
	return Info;
}

// ---- Log ----

void UWB_AIDebugSubsystem::AddLogEntry(AController* Bot, EWB_AILogKind Kind, const FString& Text)
{
#if !UE_BUILD_SHIPPING
	if (!Bot)
	{
		return;
	}
	FBotData& Data = FindOrAddData(Bot);
	FWB_AILogEntry Entry;
	Entry.Time = GetWorld()->GetTimeSeconds();
	Entry.Kind = Kind;
	Entry.Text = Text;
	Data.Log.Add(Entry);
	const int32 Size = GetLogSize(Bot);
	if (Data.Log.Num() > Size)
	{
		Data.Log.RemoveAt(0, Data.Log.Num() - Size);
	}
	OnLogEntryAdded.Broadcast(Bot, Entry);
#endif
}

TArray<FWB_AILogEntry> UWB_AIDebugSubsystem::GetBotLog(const AController* Bot) const
{
	const FBotData* Data = FindData(Bot);
	return Data ? Data->Log : TArray<FWB_AILogEntry>();
}

FString UWB_AIDebugSubsystem::ExportBotLogMarkdown(const AController* Bot) const
{
	FString Markdown = FString::Printf(TEXT("### Decision log: %s\n\n| Time | Type | Entry |\n| --- | --- | --- |\n"), *GetBotDisplayName(Bot));
	for (const FWB_AILogEntry& Entry : GetBotLog(Bot))
	{
		Markdown += FString::Printf(TEXT("| %s | %s | %s |\n"), *FormatTime(Entry.Time), KindText(Entry.Kind), *Entry.Text.Replace(TEXT("|"), TEXT("/")));
	}
	return Markdown;
}

// ---- Pause and step ----

void UWB_AIDebugSubsystem::SetBotPaused(AController* Bot, bool bPaused)
{
	AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	if (!SoccerBot)
	{
		return;
	}
	FBotData& Data = FindOrAddData(Bot);
	Data.bStepPending = false;
	if (Data.bPaused == bPaused && SoccerBot->IsDebugPaused() == bPaused)
	{
		return;
	}
	Data.bPaused = bPaused;
	if (!bPaused)
	{
		// A resumed bot plays again: it is no longer muted.
		Data.bMuted = false;
		Data.PendingTrigger = EWB_AIEvalTrigger::Debug;
	}
	SoccerBot->SetDebugPaused(bPaused);
	AddLogEntry(Bot, EWB_AILogKind::Debug, bPaused ? TEXT("Paused") : TEXT("Resumed: evaluates again from the root"));
	OnBotPauseChanged.Broadcast(Bot, bPaused);
}

void UWB_AIDebugSubsystem::SetAllBotsPaused(bool bPaused, int32 TeamIndex)
{
	for (AController* Bot : GetDebugBots(TeamIndex))
	{
		SetBotPaused(Bot, bPaused);
	}
}

void UWB_AIDebugSubsystem::StepBot(AController* Bot)
{
	AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	FBotData* Data = FindData(Bot);
	if (!SoccerBot || !Data || !Data->bPaused)
	{
		return;
	}
	Data->bStepPending = true;
	Data->PendingTrigger = EWB_AIEvalTrigger::Debug;
	AddLogEntry(Bot, EWB_AILogKind::Debug, TEXT("Step: one decision"));
	SoccerBot->SetDebugPaused(false);
}

bool UWB_AIDebugSubsystem::IsBotPaused(const AController* Bot) const
{
	const FBotData* Data = FindData(Bot);
	return Data && Data->bPaused;
}

// ---- Provoked situations ----

AActor* UWB_AIDebugSubsystem::GiveObjectToBot(AController* Bot, EWB_ThrowContext Context, int32 SizeRank)
{
	AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	APawn* Me = SoccerBot ? SoccerBot->GetPawn() : nullptr;
	UWB_PlayerCommandComponent* Commands = SoccerBot ? SoccerBot->GetCommands() : nullptr;
	UWB_PlayerStateComponent* State = SoccerBot ? SoccerBot->GetPlayerStateComponent() : nullptr;
	const UWB_SoccerAIProfile* Profile = SoccerBot ? SoccerBot->GetActiveProfile() : nullptr;
	UWorld* World = GetWorld();
	if (!Me || !Commands || !State || !Profile || !World)
	{
		return nullptr;
	}
	if (State->IsHoldingAnything())
	{
		AddLogEntry(Bot, EWB_AILogKind::Debug, TEXT("Give object: the bot already holds something"));
		return nullptr;
	}

	// Objects already in someone's hands are not free.
	TSet<AActor*> Held;
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		if (AActor* Object = UWB_FieldAIMeasureLibrary::GetHeldObject(*It))
		{
			Held.Add(Object);
		}
	}
	AActor* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Object = *It;
		const int32 Rank = UWB_FieldAIMeasureLibrary::GetActorSizeRank(Object);
		const bool bRankMatches = SizeRank < 0 ? Rank >= 1 : Rank == SizeRank;
		const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Object->GetRootComponent());
		if (!bRankMatches || Cast<APawn>(Object) || Held.Contains(Object) || !Root || !Root->IsSimulatingPhysics())
		{
			continue;
		}
		const double Distance = FVector::DistSquared(Me->GetActorLocation(), Object->GetActorLocation());
		if (Distance < BestDistance)
		{
			Best = Object;
			BestDistance = Distance;
		}
	}
	if (!Best)
	{
		AddLogEntry(Bot, EWB_AILogKind::Debug, TEXT("Give object: no free object of that size"));
		return nullptr;
	}

	// In the catch zone in front of the bot (half the grab range), at rest, then the real grab command.
	UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Best->GetRootComponent());
	const FVector Spot = Me->GetActorLocation() + Me->GetActorForwardVector() * Profile->GrabRange * 0.5f;
	Best->SetActorLocation(Spot, false, nullptr, ETeleportType::ResetPhysics);
	Root->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Root->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	if (UBlackboardComponent* Blackboard = SoccerBot->GetBlackboardComponent())
	{
		Blackboard->SetValueAsEnum(WBFieldKeys::ThrowContext, static_cast<uint8>(Context));
	}
	SoccerBot->FieldStop();
	Commands->Grab();
	AddLogEntry(Bot, EWB_AILogKind::Debug, FString::Printf(TEXT("Give object: %s (%s)"), *Best->GetName(), *UEnum::GetDisplayValueAsText(Context).ToString()));

	// The grab may need the physics of the next frames: new tries for a second (technical cadence).
	TWeakObjectPtr<AWB_SoccerAIController_Base> WeakBot(SoccerBot);
	TSharedRef<int32> Tries = MakeShared<int32>(0);
	TSharedRef<FTimerHandle> Handle = MakeShared<FTimerHandle>();
	World->GetTimerManager().SetTimer(*Handle, FTimerDelegate::CreateLambda([WeakBot, Tries, Handle, World]()
	{
		UWB_PlayerStateComponent* BotState = WeakBot.IsValid() ? WeakBot->GetPlayerStateComponent() : nullptr;
		if (!BotState || BotState->IsHoldingAnything() || ++(*Tries) >= 10)
		{
			World->GetTimerManager().ClearTimer(*Handle);
			return;
		}
		WeakBot->GetCommands()->Grab();
	}), 0.1f, true);
	return Best;
}

// ---- Tick (labels, layers, God View only) ----

namespace
{
	uint32 LayerBit(EWB_AIDebugLayer Layer)
	{
		return 1u << static_cast<uint32>(Layer);
	}

	const TCHAR* EventText(EWB_AIDebugEvent Event)
	{
		switch (Event)
		{
		case EWB_AIDebugEvent::GiveBall:        return TEXT("Give the ball");
		case EWB_AIDebugEvent::FreeBallAt:      return TEXT("Free ball at a point");
		case EWB_AIDebugEvent::PassToBot:       return TEXT("Pass signal");
		case EWB_AIDebugEvent::Go:              return TEXT("GO");
		case EWB_AIDebugEvent::Stun:            return TEXT("Stunned");
		case EWB_AIDebugEvent::EnergyEmpty:     return TEXT("Energy empty");
		case EWB_AIDebugEvent::EnergyFull:      return TEXT("Energy full");
		default:                                return TEXT("Wall declared unbreakable");
		}
	}

	FString NameWithoutSpaces(const UWB_AIDebugSubsystem& Debug, const AController* Bot)
	{
		return Debug.GetBotDisplayName(Bot).Replace(TEXT(" "), TEXT(""));
	}
}

TStatId UWB_AIDebugSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWB_AIDebugSubsystem, STATGROUP_Tickables);
}

ETickableTickType UWB_AIDebugSubsystem::GetTickableTickType() const
{
	// Conditional: IsTickable is asked every frame, Tick only runs while labels, a drawn layer or the God View are on.
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

bool UWB_AIDebugSubsystem::IsTickable() const
{
	return bTickNeeded;
}

void UWB_AIDebugSubsystem::UpdateTickNeeded()
{
	bTickNeeded = LabelMode != EWB_AILabelMode::Off || (LayerMask & ~LayerBit(EWB_AIDebugLayer::FieldLayout)) != 0 || DebugCamera == EWB_AIDebugCamera::GodView;
}

void UWB_AIDebugSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (DebugCamera == EWB_AIDebugCamera::GodView)
	{
		TickGodViewInput();
	}
	DrawLabels();
	DrawLayers();
}

void UWB_AIDebugSubsystem::Deinitialize()
{
	// The Field Layout debug is a console variable: it would stay on after this Play.
	if (LayerMask & LayerBit(EWB_AIDebugLayer::FieldLayout))
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("WB.FieldLayout.Debug")))
		{
			Variable->Set(TEXT("0"), ECVF_SetByCode);
		}
	}
	Super::Deinitialize();
}

void UWB_AIDebugSubsystem::SetStyle(const UWB_ToolsStyleProfile* InStyle)
{
	Style = const_cast<UWB_ToolsStyleProfile*>(InStyle);
	bWarnedNoStyle = false;
}

bool UWB_AIDebugSubsystem::CheckStyle(const TCHAR* Feature) const
{
	if (Style)
	{
		return true;
	}
	// No silent fallback: the feature stays off and says why once.
	if (!bWarnedNoStyle)
	{
		bWarnedNoStyle = true;
		UE_LOG(LogTemp, Warning, TEXT("AI debug: %s needs the AI Debug Style (Project Settings > Editor > WB Tools > AI Inspector), not given to this Play: it stays off."), Feature);
	}
	return false;
}

APlayerController* UWB_AIDebugSubsystem::GetFirstPlayerController() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetFirstPlayerController() : nullptr;
}

// ---- Selection ----

void UWB_AIDebugSubsystem::SetSelectedBot(AController* Bot)
{
	if (SelectedBot.Get() == Bot)
	{
		return;
	}
	SelectedBot = Bot;
	if (DebugCamera == EWB_AIDebugCamera::SelectedBot)
	{
		if (UWB_CameraModeComponent* Modes = UWB_CameraModeComponent::GetCameraModeComponent(this))
		{
			Modes->SetFollowPawn(Bot ? Bot->GetPawn() : nullptr);
		}
	}
	OnSelectionChanged.Broadcast(Bot);
}

// ---- Cameras ----

bool UWB_AIDebugSubsystem::SetDebugCamera(EWB_AIDebugCamera Camera)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	if (Camera == EWB_AIDebugCamera::GodView)
	{
		if (!CheckStyle(TEXT("The God View")))
		{
			return false;
		}
		// The field: both team zones of the Field Layout (the neutral space lies between them).
		FBox Field(ForceInit);
		if (const AWB_FieldLayout* Layout = AWB_FieldLayout::GetFieldLayout(this))
		{
			for (int32 Team = 0; Team < 2; ++Team)
			{
				if (const UWB_TeamZoneComponent* Zone = Layout->GetTeamZone(Team))
				{
					Field += Zone->Bounds.GetBox();
				}
			}
		}
		APlayerController* PlayerController = GetFirstPlayerController();
		if (!Field.IsValid || !PlayerController)
		{
			UE_LOG(LogTemp, Warning, TEXT("AI debug: God View needs a Field Layout with its two team zones (WB Tools > Level > Field Layout) and a player."));
			return false;
		}
		if (!GodView)
		{
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Parameters.ObjectFlags |= RF_Transient;
			GodView = World->SpawnActor<AWB_AIGodViewCamera>(Parameters);
		}
		if (!GodView)
		{
			return false;
		}
		if (DebugCamera != EWB_AIDebugCamera::GodView)
		{
			ViewTargetBeforeGodView = PlayerController->GetViewTarget();
			const float Yaw = PlayerController->PlayerCameraManager ? static_cast<float>(PlayerController->PlayerCameraManager->GetCameraRotation().Yaw) : 0.f;
			GodView->Frame(Field, Yaw, Style, Style->bGodViewOrthographic);
			bShowCursorBeforeGodView = PlayerController->bShowMouseCursor;
			PlayerController->bShowMouseCursor = true;
			FInputModeGameAndUI InputMode;
			InputMode.SetHideCursorDuringCapture(false);
			PlayerController->SetInputMode(InputMode);
			PlayerController->SetViewTarget(GodView);
		}
	}
	else
	{
		UWB_CameraModeComponent* Modes = UWB_CameraModeComponent::GetCameraModeComponent(this);
		if (!Modes)
		{
			UE_LOG(LogTemp, Warning, TEXT("AI debug: the camera manager of Player 1 has no UWB_CameraModeComponent: camera unchanged."));
			return false;
		}
		if (Camera == EWB_AIDebugCamera::Player2 || Camera == EWB_AIDebugCamera::Player3 || Camera == EWB_AIDebugCamera::Player4)
		{
			// Players 2 to 4: the shared camera follows their character, like a bot.
			const int32 PlayerNumber = Camera == EWB_AIDebugCamera::Player2 ? 2 : (Camera == EWB_AIDebugCamera::Player3 ? 3 : 4);
			APawn* Human = GetHumanPlayerPawn(PlayerNumber);
			if (!Human)
			{
				UE_LOG(LogTemp, Warning, TEXT("AI debug: Player %d does not play: camera unchanged."), PlayerNumber);
				return false;
			}
			LeaveGodView();
			Modes->SetFollowPawn(Human);
			Modes->SetCameraMode(WBTags::Camera_Mode_Bot);
		}
		else if (Camera == EWB_AIDebugCamera::SelectedBot)
		{
			LeaveGodView();
			AController* Bot = SelectedBot.Get();
			Modes->SetFollowPawn(Bot ? Bot->GetPawn() : nullptr);
			Modes->SetCameraMode(WBTags::Camera_Mode_Bot);
		}
		else
		{
			LeaveGodView();
			Modes->SetCameraMode(Camera == EWB_AIDebugCamera::Player1 ? WBTags::Camera_Mode_Player1 : WBTags::Camera_Mode_Ball);
		}
	}
	DebugCamera = Camera;
	UpdateTickNeeded();
	OnDisplayChanged.Broadcast();
	return true;
}

void UWB_AIDebugSubsystem::LeaveGodView()
{
	if (DebugCamera != EWB_AIDebugCamera::GodView)
	{
		return;
	}
	if (APlayerController* PlayerController = GetFirstPlayerController())
	{
		AActor* Previous = ViewTargetBeforeGodView ? ViewTargetBeforeGodView.Get() : PlayerController->GetPawn();
		PlayerController->SetViewTarget(Previous);
		PlayerController->bShowMouseCursor = bShowCursorBeforeGodView;
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
	ViewTargetBeforeGodView = nullptr;
	bFreeBallClickArmed = false;
	bPanning = false;
}

void UWB_AIDebugSubsystem::SetGodViewOrthographic(bool bOrthographic)
{
	if (GodView)
	{
		GodView->SetOrthographic(bOrthographic);
		OnDisplayChanged.Broadcast();
	}
}

bool UWB_AIDebugSubsystem::IsGodViewOrthographic() const
{
	return GodView ? GodView->IsOrthographic() : (Style && Style->bGodViewOrthographic);
}

void UWB_AIDebugSubsystem::ResetGodViewFraming()
{
	if (GodView)
	{
		GodView->ResetFraming();
	}
}

void UWB_AIDebugSubsystem::TickGodViewInput()
{
	APlayerController* PlayerController = GetFirstPlayerController();
	if (!PlayerController || !GodView || !Style)
	{
		return;
	}
	// The match sets its own view target at some events (roster, respawn): the God View takes it back.
	if (PlayerController->GetViewTarget() != GodView)
	{
		ViewTargetBeforeGodView = PlayerController->GetViewTarget();
		PlayerController->SetViewTarget(GodView);
	}
	float MouseX = 0.f;
	float MouseY = 0.f;
	const bool bHasMouse = PlayerController->GetMousePosition(MouseX, MouseY);
	int32 ViewportWidth = 0;
	int32 ViewportHeight = 0;
	PlayerController->GetViewportSize(ViewportWidth, ViewportHeight);

	if (PlayerController->WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		GodView->Zoom(1.f);
	}
	if (PlayerController->WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		GodView->Zoom(-1.f);
	}
	if (bHasMouse && PlayerController->IsInputKeyDown(EKeys::RightMouseButton))
	{
		const FVector2D Now(MouseX, MouseY);
		if (bPanning)
		{
			GodView->Pan(Now - LastMousePosition, static_cast<float>(ViewportWidth));
		}
		LastMousePosition = Now;
		bPanning = true;
	}
	else
	{
		bPanning = false;
	}

	FVector Origin;
	FVector Direction;
	if (!bHasMouse || !PlayerController->WasInputKeyJustPressed(EKeys::LeftMouseButton) || !PlayerController->DeprojectScreenPositionToWorld(MouseX, MouseY, Origin, Direction))
	{
		return;
	}
	if (bFreeBallClickArmed)
	{
		bFreeBallClickArmed = false;
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(WBGodViewBallPoint), false);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Direction * HALF_WORLD_MAX, ECC_Visibility, Params))
		{
			FString Message;
			TriggerEvent(EWB_AIDebugEvent::FreeBallAt, SelectedBot.Get(), Hit.ImpactPoint, Message);
		}
		OnDisplayChanged.Broadcast();
		return;
	}
	// Selection: the bot nearest to the mouse ray (field bots and goalkeepers).
	AController* Best = nullptr;
	float BestDistance = Style->GodViewPickRadius;
	for (AController* Bot : GetDebugBots(-1))
	{
		if (const APawn* Pawn = Bot->GetPawn())
		{
			const float Distance = static_cast<float>(FMath::PointDistToLine(Pawn->GetActorLocation(), Direction, Origin));
			if (Distance <= BestDistance)
			{
				BestDistance = Distance;
				Best = Bot;
			}
		}
	}
	if (Best)
	{
		SetSelectedBot(Best);
	}
}

// ---- World labels ----

void UWB_AIDebugSubsystem::SetLabelMode(EWB_AILabelMode Mode)
{
	LabelMode = Mode;
	UpdateTickNeeded();
	OnDisplayChanged.Broadcast();
}

void UWB_AIDebugSubsystem::DrawLabels() const
{
	if (LabelMode == EWB_AILabelMode::Off || !CheckStyle(TEXT("The world labels")))
	{
		return;
	}
	TArray<AController*> Shown;
	if (LabelMode == EWB_AILabelMode::All)
	{
		Shown = GetDebugBots(-1);
	}
	else if (AController* Selected = SelectedBot.Get())
	{
		Shown.Add(Selected);
	}
	for (AController* Bot : Shown)
	{
		APawn* Pawn = Bot ? Bot->GetPawn() : nullptr;
		const FBotData* Data = FindData(Bot);
		if (!Pawn || !Data)
		{
			continue;
		}
		FString Text = GetBotDisplayName(Bot);
		if (!Data->Snapshot.ActiveChain.IsEmpty())
		{
			Text += FString::Printf(TEXT("\n%s > %s"), *Data->Snapshot.ActiveChain, *Data->Snapshot.ActiveTask);
		}
		if (Data->bMuted || Data->bPaused)
		{
			Text += Data->bMuted ? TEXT("\nMUTED") : TEXT("\nPAUSED");
		}
		FWB_TeamDefinition Definition;
		UWB_TeamLibrary::GetTeamDefinition(this, TeamOfBot(Bot), Definition);
		const FLinearColor Color = Bot == SelectedBot.Get() ? Style->Active : Definition.LabelColor;
		UWB_DebugTextSubsystem::DrawChannelText(this, WBTags::Debug_Overhead_AILabel, Pawn, FVector(0.f, 0.f, Style->LabelHeight), Text, Color, 0.f, Style->LabelFontScale);
	}
}

// ---- Solo / Mute ----

void UWB_AIDebugSubsystem::SetBotMuted(AController* Bot, bool bMuted)
{
	FBotData* Data = FindData(Bot);
	if (!Data || !Cast<AWB_SoccerAIController_Base>(Bot) || Data->bMuted == bMuted)
	{
		return;
	}
	SetBotPaused(Bot, bMuted);
	if (FBotData* After = FindData(Bot))
	{
		After->bMuted = bMuted;
	}
	AddLogEntry(Bot, EWB_AILogKind::Debug, bMuted ? TEXT("Muted") : TEXT("Unmuted"));
	OnDisplayChanged.Broadcast();
}

bool UWB_AIDebugSubsystem::IsBotMuted(const AController* Bot) const
{
	const FBotData* Data = FindData(Bot);
	return Data && Data->bMuted;
}

void UWB_AIDebugSubsystem::SetSolo(AController* Bot)
{
	SoloBot = Bot;
	for (AController* Other : GetDebugBots(-1))
	{
		SetBotMuted(Other, Bot && Other != Bot);
	}
	if (Bot)
	{
		AddLogEntry(Bot, EWB_AILogKind::Debug, TEXT("Solo: every other bot is muted"));
	}
	OnDisplayChanged.Broadcast();
}

// ---- Active debug settings ----

TArray<FString> UWB_AIDebugSubsystem::GetActiveDebugSettings() const
{
	TArray<FString> Lines;
	if (const AController* Solo = SoloBot.Get())
	{
		Lines.Add(FString::Printf(TEXT("Solo: %s"), *GetBotDisplayName(Solo)));
	}
	for (const FWB_AIGateOverride& Override : Overrides)
	{
		const FString ScopeText = Override.Scope == EWB_AIGateScope::Bot ? GetBotDisplayName(Override.Bot)
			: (Override.Scope == EWB_AIGateScope::Team ? FString::Printf(TEXT("team %d"), Override.TeamIndex) : FString(TEXT("all bots")));
		FString Value;
		if (Override.Mode == EWB_AIGateMode::Forced && !Override.Tag.ToString().StartsWith(TEXT("AI.Branch")))
		{
			Value = Override.Tag.ToString().StartsWith(TEXT("AI.Measure")) ? FString::Printf(TEXT(" = %s"), *FString::SanitizeFloat(Override.ForcedValue))
				: FString::Printf(TEXT(" = %d"), Override.ForcedResult);
		}
		Lines.Add(FString::Printf(TEXT("%s: %s%s (%s)"), *Override.Tag.ToString(), ModeText(Override.Mode), *Value, *ScopeText));
	}
	for (AController* Bot : GetDebugBots(-1))
	{
		const FBotData* Data = FindData(Bot);
		if (Data && Data->bMuted && !SoloBot.IsValid())
		{
			Lines.Add(FString::Printf(TEXT("Mute: %s"), *GetBotDisplayName(Bot)));
		}
		else if (Data && Data->bPaused && !Data->bMuted)
		{
			Lines.Add(FString::Printf(TEXT("Paused: %s"), *GetBotDisplayName(Bot)));
		}
	}
	return Lines;
}

void UWB_AIDebugSubsystem::ResetAllDebugSettings()
{
	PendingBotGates.Reset();
	PendingMutedBots.Reset();
	PendingSoloBot.Reset();
	ResetAllGates();
	SetSolo(nullptr);
	SetAllBotsPaused(false);
	OnDisplayChanged.Broadcast();
}

TArray<APawn*> UWB_AIDebugSubsystem::GetTargetOptions(AController* Bot) const
{
	TArray<APawn*> Members;
	TArray<APawn*> Opponents;
	if (const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, TeamOfBot(Bot)))
	{
		Coordinator->GatherFieldPlayers(Members, Opponents);
	}
	return Opponents;
}

bool UWB_AIDebugSubsystem::GetBotDraw(const AController* Bot, FGameplayTag Tag, FWB_AIDrawRecord& OutDraw) const
{
	const FBotData* Data = FindData(Bot);
	const FWB_AIDrawRecord* Draw = Data ? Data->Draws.Find(Tag) : nullptr;
	if (!Draw)
	{
		return false;
	}
	OutDraw = *Draw;
	return true;
}

// ---- 3D layers ----

void UWB_AIDebugSubsystem::SetLayer(EWB_AIDebugLayer Layer, bool bOn)
{
	LayerMask = bOn ? (LayerMask | LayerBit(Layer)) : (LayerMask & ~LayerBit(Layer));
	if (!bOn)
	{
		for (TPair<TWeakObjectPtr<AController>, FBotData>& Pair : Bots)
		{
			Pair.Value.Geometry.Remove(Layer);
		}
	}
	if (Layer == EWB_AIDebugLayer::FieldLayout)
	{
		// Bands and zones: the debug of the Field Layout itself, not drawn again here.
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("WB.FieldLayout.Debug")))
		{
			Variable->Set(bOn ? TEXT("1") : TEXT("0"), ECVF_SetByCode);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("AI debug: console variable WB.FieldLayout.Debug not found: layer Bands and zones unavailable."));
		}
	}
	UpdateTickNeeded();
	OnDisplayChanged.Broadcast();
}

bool UWB_AIDebugSubsystem::IsLayerOn(EWB_AIDebugLayer Layer) const
{
	return (LayerMask & LayerBit(Layer)) != 0;
}

void UWB_AIDebugSubsystem::SetLayersForAllBots(bool bAllBots)
{
	bLayersForAllBots = bAllBots;
	OnDisplayChanged.Broadcast();
}

bool UWB_AIDebugSubsystem::WantsGeometry(EWB_AIDebugLayer Layer, const AController* Bot) const
{
	return (LayerMask & LayerBit(Layer)) != 0 && Bot && (bLayersForAllBots || SelectedBot.Get() == Bot);
}

void UWB_AIDebugSubsystem::RecordGeometry(const AController* Bot, EWB_AIDebugLayer Layer, const TArray<FWB_AIRay>& Rays, bool bAppend)
{
	if (!WantsGeometry(Layer, Bot))
	{
		return;
	}
	TArray<FWB_AIRay>& Stored = FindOrAddData(Bot).Geometry.FindOrAdd(Layer);
	if (!bAppend)
	{
		Stored.Reset();
	}
	Stored.Append(Rays);
}

const FWB_AIDebugLayerStyle* UWB_AIDebugSubsystem::FindLayerStyle(EWB_AIDebugLayer Layer) const
{
	const FWB_AIDebugLayerStyle* Found = Style ? Style->LayerStyles.Find(Layer) : nullptr;
	if (!Found && !WarnedLayerStyles.Contains(Layer))
	{
		// No silent fallback: the layer stays empty and says why once.
		WarnedLayerStyles.Add(Layer);
		UE_LOG(LogTemp, Warning, TEXT("AI debug: layer %s has no look in the AI Debug Style (LayerStyles of DA_ToolsStyle_Default): not drawn."),
			*UEnum::GetDisplayValueAsText(Layer).ToString());
	}
	return Found;
}

namespace
{
	/** Feet of a character (bottom of its collision). */
	FVector FeetOf(const AActor* Actor)
	{
		return Actor->GetActorLocation() - FVector(0.f, 0.f, Actor->GetSimpleCollisionHalfHeight());
	}
}

void UWB_AIDebugSubsystem::DrawLayers() const
{
	if ((LayerMask & ~LayerBit(EWB_AIDebugLayer::FieldLayout)) == 0 || !CheckStyle(TEXT("The 3D layers")))
	{
		return;
	}
	UWorld* World = GetWorld();
	auto Line = [World](const FVector& Start, const FVector& End, const FLinearColor& Color, float Thickness)
	{
		DrawDebugLine(World, Start, End, Color.ToFColor(true), false, -1.f, 0, Thickness);
	};
	TArray<AController*> Shown;
	if (bLayersForAllBots)
	{
		Shown = GetDebugBots(-1);
	}
	else if (AController* Selected = SelectedBot.Get())
	{
		Shown.Add(Selected);
	}
	TSet<int32> Teams;
	for (AController* Bot : Shown)
	{
		const FBotData* Data = FindData(Bot);
		const APawn* Pawn = Bot ? Bot->GetPawn() : nullptr;
		const AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
		if (!Data || !Pawn)
		{
			continue;
		}
		const int32 Team = TeamOfBot(Bot);
		Teams.Add(Team);

		// Geometry handed by the measures (only while their layer is on), each layer at its own height and in its own colors.
		for (const TPair<EWB_AIDebugLayer, TArray<FWB_AIRay>>& Pair : Data->Geometry)
		{
			const FWB_AIDebugLayerStyle* Look = IsLayerOn(Pair.Key) ? FindLayerStyle(Pair.Key) : nullptr;
			if (!Look)
			{
				continue;
			}
			const FVector Lift(0.f, 0.f, Look->HeightOffset);
			for (const FWB_AIRay& Ray : Pair.Value)
			{
				Line(Ray.Start + Lift, Ray.End + Lift, Ray.bBlocked ? Look->Blocked : Look->Clear, Look->Thickness);
			}
		}

		// Marking target: an arrow above the heads and a ring under the target.
		if (const FWB_AIDebugLayerStyle* Look = IsLayerOn(EWB_AIDebugLayer::MarkTarget) ? FindLayerStyle(EWB_AIDebugLayer::MarkTarget) : nullptr)
		{
			FWB_FieldMemberState State;
			const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, Team);
			if (Coordinator && Coordinator->GetFieldMemberState(Pawn, State) && State.ChaseTarget)
			{
				const FVector Lift(0.f, 0.f, Look->HeightOffset);
				DrawDebugDirectionalArrow(World, Pawn->GetActorLocation() + Lift, State.ChaseTarget->GetActorLocation() + Lift, Look->MarkSize * 0.5f,
					Look->Clear.ToFColor(true), false, -1.f, 0, Look->Thickness);
				DrawDebugCircle(World, FeetOf(State.ChaseTarget) + FVector(0.f, 0.f, 2.f), Look->MarkSize, 24, Look->Blocked.ToFColor(true), false, -1.f, 0,
					Look->Thickness, FVector::ForwardVector, FVector::RightVector, false);
			}
		}

		// Destination: the rest of the path being followed, and the point it heads to.
		if (const FWB_AIDebugLayerStyle* Look = (SoccerBot && IsLayerOn(EWB_AIDebugLayer::Destination)) ? FindLayerStyle(EWB_AIDebugLayer::Destination) : nullptr)
		{
			TArray<FVector> Points;
			int32 Index = 0;
			FVector Target;
			SoccerBot->GetDebugPath(Points, Index, Target);
			if (Points.IsValidIndex(Index))
			{
				const FVector Lift(0.f, 0.f, Look->HeightOffset);
				FVector Previous = FeetOf(Pawn);
				for (int32 Point = Index; Point < Points.Num(); ++Point)
				{
					Line(Previous + Lift, Points[Point] + Lift, Look->Clear, Look->Thickness);
					Previous = Points[Point];
				}
				DrawDebugCircle(World, Points.Last() + Lift, Look->MarkSize, 16, Look->Blocked.ToFColor(true), false, -1.f, 0, Look->Thickness,
					FVector::ForwardVector, FVector::RightVector, false);
				Line(Points.Last() + Lift, Points.Last() + Lift + FVector(0.f, 0.f, Look->MarkSize * 2.f), Look->Blocked, Look->Thickness);
			}
		}

		// Perception: facing, sight cone and a line to each character or ball it sees (objects: a point).
		if (const FWB_AIDebugLayerStyle* Look = (SoccerBot && IsLayerOn(EWB_AIDebugLayer::Perception)) ? FindLayerStyle(EWB_AIDebugLayer::Perception) : nullptr)
		{
			const FVector Eye = Pawn->GetActorLocation() + FVector(0.f, 0.f, Look->HeightOffset);
			const FVector Forward = Pawn->GetActorForwardVector().GetSafeNormal2D();
			DrawDebugDirectionalArrow(World, Eye, Eye + Forward * Look->MarkSize, Look->MarkSize * 0.3f, Look->Blocked.ToFColor(true), false, -1.f, 0, Look->Thickness * 2.f);
			float Radius = 0.f;
			float HalfAngle = 0.f;
			if (SoccerBot->GetDebugSight(Radius, HalfAngle) && Radius > 0.f)
			{
				// Cone edges and its arc, flat at eye height (arc segments: technical).
				constexpr int32 ArcSegments = 12;
				FVector Previous = Eye + Forward.RotateAngleAxis(-HalfAngle, FVector::UpVector) * Radius;
				Line(Eye, Previous, Look->Clear, Look->Thickness);
				for (int32 Segment = 1; Segment <= ArcSegments; ++Segment)
				{
					const float Yaw = FMath::Lerp(-HalfAngle, HalfAngle, static_cast<float>(Segment) / ArcSegments);
					const FVector Next = Eye + Forward.RotateAngleAxis(Yaw, FVector::UpVector) * Radius;
					Line(Previous, Next, Look->Clear, Look->Thickness);
					Previous = Next;
				}
				Line(Eye, Previous, Look->Clear, Look->Thickness);
			}
			if (SoccerBot->Perception)
			{
				TArray<AActor*> Seen;
				SoccerBot->Perception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Seen);
				TArray<AActor*> Balls;
				UWB_BallPossessionSubsystem::GetRegisteredBalls(this, Balls);
				for (const AActor* Actor : Seen)
				{
					if (!Actor || Actor == Pawn)
					{
						continue;
					}
					if (Cast<APawn>(Actor) || Balls.Contains(Actor))
					{
						Line(Eye, Actor->GetActorLocation(), Look->Clear, Look->Thickness);
					}
					else
					{
						DrawDebugPoint(World, Actor->GetActorLocation(), Look->MarkSize * 0.1f, Look->Clear.ToFColor(true), false, -1.f, 0);
					}
				}
			}
		}
	}
	for (const int32 Team : Teams)
	{
		const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, Team);
		if (!Coordinator)
		{
			continue;
		}
		if (const FWB_AIDebugLayerStyle* Look = IsLayerOn(EWB_AIDebugLayer::UnbreakableWalls) ? FindLayerStyle(EWB_AIDebugLayer::UnbreakableWalls) : nullptr)
		{
			for (const AActor* Wall : Coordinator->GetUnbreakableWalls())
			{
				const FBox Box = Wall->GetComponentsBoundingBox();
				DrawDebugBox(World, Box.GetCenter() + FVector(0.f, 0.f, Look->HeightOffset), Box.GetExtent(), Look->Clear.ToFColor(true), false, -1.f, 0, Look->Thickness);
			}
		}
		if (const FWB_AIDebugLayerStyle* Look = IsLayerOn(EWB_AIDebugLayer::Tokens) ? FindLayerStyle(EWB_AIDebugLayer::Tokens) : nullptr)
		{
			// A token holder: a post from its feet, MarkSize high.
			for (const APawn* Holder : Coordinator->GetTokenHolders())
			{
				const FVector Feet = FeetOf(Holder) + FVector(0.f, 0.f, Look->HeightOffset);
				Line(Feet, Feet + FVector(0.f, 0.f, Look->MarkSize), Look->Clear, Look->Thickness);
			}
		}
	}
}

int32 UWB_AIDebugSubsystem::GetLayerItemCount(AController* Bot, EWB_AIDebugLayer Layer) const
{
	const FBotData* Data = FindData(Bot);
	const APawn* Pawn = Bot ? Bot->GetPawn() : nullptr;
	const AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	if (!Data || !Pawn || !IsLayerOn(Layer))
	{
		return 0;
	}
	const UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, TeamOfBot(Bot));
	switch (Layer)
	{
	case EWB_AIDebugLayer::FieldLayout:
		return 1;
	case EWB_AIDebugLayer::MarkTarget:
	{
		FWB_FieldMemberState State;
		return Coordinator && Coordinator->GetFieldMemberState(Pawn, State) && State.ChaseTarget ? 1 : 0;
	}
	case EWB_AIDebugLayer::UnbreakableWalls:
		return Coordinator ? Coordinator->GetUnbreakableWalls().Num() : 0;
	case EWB_AIDebugLayer::Tokens:
		return Coordinator ? Coordinator->GetTokenHolders().Num() : 0;
	case EWB_AIDebugLayer::Destination:
	{
		TArray<FVector> Points;
		int32 Index = 0;
		FVector Target;
		if (SoccerBot)
		{
			SoccerBot->GetDebugPath(Points, Index, Target);
		}
		return FMath::Max(0, Points.Num() - Index);
	}
	case EWB_AIDebugLayer::Perception:
	{
		TArray<AActor*> Seen;
		if (SoccerBot && SoccerBot->Perception)
		{
			SoccerBot->Perception->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), Seen);
		}
		return Seen.Num() + 1;
	}
	default:
	{
		const TArray<FWB_AIRay>* Rays = Data->Geometry.Find(Layer);
		return Rays ? Rays->Num() : 0;
	}
	}
}

// ---- Provoked situations ----

AActor* UWB_AIDebugSubsystem::GetMatchBall() const
{
	TArray<AActor*> Balls;
	UWB_BallPossessionSubsystem::GetRegisteredBalls(this, Balls);
	return Balls.Num() > 0 ? Balls[0] : nullptr;
}

void UWB_AIDebugSubsystem::ReleaseBall(AActor* Ball) const
{
	AActor* Possessor = UWB_BallPossessionSubsystem::GetBallPossessor(this, Ball);
	if (UWB_BallDribbleComponent* Dribble = Possessor ? Possessor->FindComponentByClass<UWB_BallDribbleComponent>() : nullptr)
	{
		Dribble->StopDribble();
	}
}

void UWB_AIDebugSubsystem::ArmFreeBallClick()
{
	bFreeBallClickArmed = true;
	OnDisplayChanged.Broadcast();
}

bool UWB_AIDebugSubsystem::TriggerEvent(EWB_AIDebugEvent Event, AController* Bot, FVector Point, FString& OutMessage)
{
	UWorld* World = GetWorld();
	APawn* Pawn = Bot ? Bot->GetPawn() : nullptr;
	const bool bNeedsBot = Event != EWB_AIDebugEvent::Go && Event != EWB_AIDebugEvent::FreeBallAt;
	bool bDone = false;
	auto Finish = [&](bool bSuccess, const FString& Message)
	{
		bDone = bSuccess;
		OutMessage = FString::Printf(TEXT("%s: %s"), EventText(Event), *Message);
		if (Bot)
		{
			AddLogEntry(Bot, EWB_AILogKind::Debug, FString::Printf(TEXT("Provoked: %s"), *OutMessage));
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("AI debug, provoked: %s"), *OutMessage);
		}
		return bDone;
	};
	if (!World || (bNeedsBot && !Pawn))
	{
		return Finish(false, TEXT("no bot selected"));
	}
	AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	UWB_PlayerCommandComponent* Commands = Pawn ? Pawn->FindComponentByClass<UWB_PlayerCommandComponent>() : nullptr;

	switch (Event)
	{
	case EWB_AIDebugEvent::GiveBall:
	case EWB_AIDebugEvent::FreeBallAt:
	{
		AActor* Ball = GetMatchBall();
		UPrimitiveComponent* BallRoot = Ball ? Cast<UPrimitiveComponent>(Ball->GetRootComponent()) : nullptr;
		if (!BallRoot)
		{
			return Finish(false, TEXT("no ball in the level"));
		}
		FVector Spot = Point;
		if (Event == EWB_AIDebugEvent::GiveBall)
		{
			// At the feet of the bot, touching its capsule: it catches it by walking (the real catch).
			const ACharacter* Character = Cast<ACharacter>(Pawn);
			const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
			const float Radius = Capsule ? Capsule->GetScaledCapsuleRadius() : 0.f;
			const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
			const float BallRadius = static_cast<float>(Ball->GetComponentsBoundingBox().GetExtent().Z);
			Spot = Pawn->GetActorLocation() + Pawn->GetActorForwardVector() * Radius - FVector(0.f, 0.f, HalfHeight - BallRadius);
		}
		else
		{
			if (!CheckStyle(TEXT("Free ball at a point")))
			{
				return Finish(false, TEXT("no AI Debug Style"));
			}
			Spot += FVector(0.f, 0.f, Style->FreeBallDropHeight);
		}
		ReleaseBall(Ball);
		Ball->SetActorLocation(Spot, false, nullptr, ETeleportType::ResetPhysics);
		BallRoot->SetPhysicsLinearVelocity(FVector::ZeroVector);
		BallRoot->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		return Finish(true, FString::Printf(TEXT("ball at %s"), *Spot.ToCompactString()));
	}
	case EWB_AIDebugEvent::PassToBot:
	{
		AActor* Ball = GetMatchBall();
		APawn* Carrier = Cast<APawn>(UWB_BallPossessionSubsystem::GetBallPossessor(this, Ball));
		if (!Carrier || Carrier == Pawn || UWB_TeamLibrary::GetTeamOf(Carrier) != UWB_TeamLibrary::GetTeamOf(Pawn))
		{
			return Finish(false, TEXT("no ally of the bot holds the ball"));
		}
		UWB_PlayerCommandComponent* CarrierCommands = Carrier->FindComponentByClass<UWB_PlayerCommandComponent>();
		const bool bPassed = CarrierCommands && CarrierCommands->RequestPass(Pawn);
		return Finish(bPassed, bPassed ? FString::Printf(TEXT("%s passes"), *Carrier->GetName()) : FString(TEXT("pass refused by the pass command")));
	}
	case EWB_AIDebugEvent::Go:
		UWB_TeamCoordinatorComponent::NotifyKickoffGo(this);
		return Finish(true, TEXT("kickoff GO sent"));
	case EWB_AIDebugEvent::Stun:
	{
		// A real thrown hit: the nearest free object, thrown by the nearest enemy, just over the stun speed.
		UWB_PlayerHitComponent* Hit = Pawn->FindComponentByClass<UWB_PlayerHitComponent>();
		const UWB_PlayerHitProfile* HitProfile = Hit ? Hit->GetActiveHitProfile() : nullptr;
		float EnemyDistance = 0.f;
		APawn* Enemy = UWB_FieldAIMeasureLibrary::FindNearestPawn(Pawn->GetActorLocation(), GetTargetOptions(Bot), EnemyDistance);
		if (!HitProfile || !Enemy)
		{
			return Finish(false, TEXT("no hit profile or no enemy"));
		}
		AActor* Object = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(It->GetRootComponent());
			if (Cast<APawn>(*It) || !Root || !Root->IsSimulatingPhysics() || UWB_FieldAIMeasureLibrary::GetActorSizeRank(*It) < 0)
			{
				continue;
			}
			const double Distance = FVector::DistSquared(It->GetActorLocation(), Pawn->GetActorLocation());
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Object = *It;
			}
		}
		if (!Object)
		{
			return Finish(false, TEXT("no physics object to throw"));
		}
		UWB_FeedbackLibrary::SetResponsiblePawn(Object, Enemy);
		const FVector Direction = (Pawn->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
		// One cm/s over the threshold of the hit profile (technical margin).
		const bool bStunned = Hit->ReceiveThrownHit(Object, Direction * (HitProfile->StunMinImpactSpeed + 1.f), false);
		return Finish(bStunned, bStunned ? FString::Printf(TEXT("hit by %s thrown by %s"), *Object->GetName(), *Enemy->GetName())
			: FString(TEXT("refused by the hit rules (grace, state, feint)")));
	}
	case EWB_AIDebugEvent::EnergyEmpty:
	case EWB_AIDebugEvent::EnergyFull:
	{
		const double Value = Event == EWB_AIDebugEvent::EnergyFull ? 1.0 : 0.0;
		FProperty* Property = Commands ? FindFProperty<FProperty>(Pawn->GetClass(), Commands->EnergyPercentVariable) : nullptr;
		if (FFloatProperty* FloatProperty = CastField<FFloatProperty>(Property))
		{
			FloatProperty->SetPropertyValue_InContainer(Pawn, static_cast<float>(Value));
		}
		else if (FDoubleProperty* DoubleProperty = CastField<FDoubleProperty>(Property))
		{
			DoubleProperty->SetPropertyValue_InContainer(Pawn, Value);
		}
		else
		{
			return Finish(false, TEXT("energy variable of the character not found (EnergyPercentVariable)"));
		}
		return Finish(true, FString::Printf(TEXT("energy %.0f %%"), Value * 100.0));
	}
	case EWB_AIDebugEvent::WallUnbreakable:
	{
		UWB_TeamCoordinatorComponent* Coordinator = UWB_TeamCoordinatorComponent::GetTeamCoordinator(this, TeamOfBot(Bot));
		const UWB_SoccerAIProfile* Profile = SoccerBot ? SoccerBot->GetActiveProfile() : nullptr;
		AActor* Wall = nullptr;
		if (const UBlackboardComponent* Blackboard = SoccerBot ? SoccerBot->GetBlackboardComponent() : nullptr)
		{
			Wall = Cast<AActor>(Blackboard->GetValueAsObject(WBFieldKeys::WallToBreak));
		}
		if (!Wall && Profile)
		{
			const FWB_FieldPlayerAISettings& Settings = Profile->FieldPlayer;
			Wall = UWB_FieldAIMeasureLibrary::FindWallAhead(this, Pawn->GetActorLocation(), Pawn->GetActorForwardVector(), Settings.WallFanAngle, Settings.WallFanRange,
				Settings.WallFanRayCount, Pawn);
		}
		if (!Coordinator || !Wall)
		{
			return Finish(false, TEXT("no breakable wall in front of the bot"));
		}
		Coordinator->MarkWallUnbreakable(Pawn, Wall, TEXT("declared unbreakable by the debug"));
		return Finish(true, Wall->GetName());
	}
	default:
		return Finish(false, TEXT("unknown event"));
	}
}

// ---- Presets ----

void UWB_AIDebugSubsystem::CaptureToPreset(UWB_AIDebugPreset* Preset) const
{
	if (!Preset)
	{
		return;
	}
	Preset->Gates.Reset();
	for (const FWB_AIGateOverride& Override : Overrides)
	{
		FWB_AIDebugPresetGate& Gate = Preset->Gates.AddDefaulted_GetRef();
		Gate.Tag = Override.Tag;
		Gate.Mode = Override.Mode;
		Gate.Scope = Override.Scope;
		Gate.TeamIndex = Override.TeamIndex;
		Gate.BotName = Override.Bot ? NameWithoutSpaces(*this, Override.Bot) : FString();
		Gate.ForcedValue = Override.ForcedValue;
		Gate.ForcedResult = Override.ForcedResult;
	}
	Preset->MutedBots.Reset();
	Preset->SoloBot = SoloBot.IsValid() ? NameWithoutSpaces(*this, SoloBot.Get()) : FString();
	if (!SoloBot.IsValid())
	{
		for (AController* Bot : GetDebugBots(-1))
		{
			if (IsBotMuted(Bot))
			{
				Preset->MutedBots.Add(NameWithoutSpaces(*this, Bot));
			}
		}
	}
	Preset->bApplySeed = true;
	Preset->Seed = Seed;
	Preset->Layers.Reset();
	for (int32 Index = 0; Index <= static_cast<int32>(WB_LastAIDebugLayer); ++Index)
	{
		if (IsLayerOn(static_cast<EWB_AIDebugLayer>(Index)))
		{
			Preset->Layers.Add(static_cast<EWB_AIDebugLayer>(Index));
		}
	}
	Preset->bLayersForAllBots = bLayersForAllBots;
	Preset->LabelMode = LabelMode;
	Preset->HiddenOverheadChannels = UWB_DebugTextSubsystem::GetHiddenOverheadChannels(this);
}

void UWB_AIDebugSubsystem::ApplyPreset(const UWB_AIDebugPreset* Preset)
{
	if (!Preset)
	{
		return;
	}
	ResetAllDebugSettings();
	for (const FWB_AIDebugPresetGate& Gate : Preset->Gates)
	{
		if (Gate.Scope == EWB_AIGateScope::Bot)
		{
			if (AController* Bot = FindBotByName(Gate.BotName))
			{
				SetGate(Gate.Tag, Gate.Mode, Gate.Scope, Bot, -1, Gate.ForcedValue, Gate.ForcedResult);
			}
			else
			{
				PendingBotGates.Add(Gate);
			}
			continue;
		}
		SetGate(Gate.Tag, Gate.Mode, Gate.Scope, nullptr, Gate.TeamIndex, Gate.ForcedValue, Gate.ForcedResult);
	}
	if (!Preset->SoloBot.IsEmpty())
	{
		if (AController* Bot = FindBotByName(Preset->SoloBot))
		{
			SetSolo(Bot);
		}
		else
		{
			PendingSoloBot = Preset->SoloBot;
		}
	}
	for (const FString& Name : Preset->MutedBots)
	{
		if (AController* Bot = FindBotByName(Name))
		{
			SetBotMuted(Bot, true);
		}
		else
		{
			PendingMutedBots.Add(Name);
		}
	}
	if (Preset->bApplySeed)
	{
		SetSeed(Preset->Seed);
	}
	for (int32 Index = 0; Index <= static_cast<int32>(WB_LastAIDebugLayer); ++Index)
	{
		const EWB_AIDebugLayer Layer = static_cast<EWB_AIDebugLayer>(Index);
		const bool bOn = Preset->Layers.Contains(Layer);
		if (bOn != IsLayerOn(Layer))
		{
			SetLayer(Layer, bOn);
		}
	}
	SetLayersForAllBots(Preset->bLayersForAllBots);
	SetLabelMode(Preset->LabelMode);
	UWB_DebugTextSubsystem::SetHiddenOverheadChannels(this, Preset->HiddenOverheadChannels);
	UE_LOG(LogTemp, Display, TEXT("AI debug: preset %s applied (%d switches, %d waiting for their bot)."), *Preset->GetName(), Preset->Gates.Num(), PendingBotGates.Num());
}

void UWB_AIDebugSubsystem::ApplyPendingPresetTo(AController* Bot)
{
	if (PendingBotGates.IsEmpty() && PendingMutedBots.IsEmpty() && PendingSoloBot.IsEmpty())
	{
		return;
	}
	const FString Name = NameWithoutSpaces(*this, Bot);
	TArray<FWB_AIDebugPresetGate> Ready;
	PendingBotGates.RemoveAll([&](const FWB_AIDebugPresetGate& Gate)
	{
		if (Gate.BotName.Equals(Name, ESearchCase::IgnoreCase))
		{
			Ready.Add(Gate);
			return true;
		}
		return false;
	});
	for (const FWB_AIDebugPresetGate& Gate : Ready)
	{
		SetGate(Gate.Tag, Gate.Mode, Gate.Scope, Bot, -1, Gate.ForcedValue, Gate.ForcedResult);
	}
	if (PendingSoloBot.Equals(Name, ESearchCase::IgnoreCase))
	{
		PendingSoloBot.Reset();
		SetSolo(Bot);
	}
	if (PendingMutedBots.RemoveAll([&Name](const FString& Muted) { return Muted.Equals(Name, ESearchCase::IgnoreCase); }) > 0)
	{
		SetBotMuted(Bot, true);
	}
}

// ---- Console commands WB.AI.* ----

#if !UE_BUILD_SHIPPING
namespace
{
	/** Bots of a console argument: a bot name, team0 / team1, or all (empty = all). */
	TArray<AController*> ResolveBots(const UWB_AIDebugSubsystem* Debug, const FString& Arg, EWB_AIGateScope& OutScope, int32& OutTeam)
	{
		OutTeam = -1;
		if (Arg.IsEmpty() || Arg.Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			OutScope = EWB_AIGateScope::All;
			return Debug->GetDebugBots(-1);
		}
		if (Arg.StartsWith(TEXT("team"), ESearchCase::IgnoreCase))
		{
			OutScope = EWB_AIGateScope::Team;
			OutTeam = FCString::Atoi(*Arg.RightChop(4));
			return Debug->GetDebugBots(OutTeam);
		}
		OutScope = EWB_AIGateScope::Bot;
		AController* Bot = Debug->FindBotByName(Arg);
		return Bot ? TArray<AController*>{ Bot } : TArray<AController*>();
	}

	FAutoConsoleCommandWithWorldAndArgs GAIGateCommand(
		TEXT("WB.AI.Gate"),
		TEXT("Sets a debug switch of the field AI. WB.AI.Gate <Tag> <Auto|Off|Forced> [Bot|team0|team1|all] [Value]. Value: forced measure value or forced result (draw option, band 1-3, task 1-4, tokens)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
			if (!Debug || Args.Num() < 2)
			{
				UE_LOG(LogTemp, Display, TEXT("WB.AI.Gate <Tag> <Auto|Off|Forced> [Bot|team0|team1|all] [Value]"));
				return;
			}
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Args[0]), false);
			if (!Tag.IsValid())
			{
				UE_LOG(LogTemp, Warning, TEXT("WB.AI.Gate: unknown tag %s."), *Args[0]);
				return;
			}
			EWB_AIGateMode Mode = EWB_AIGateMode::Auto;
			if (Args[1].Equals(TEXT("Off"), ESearchCase::IgnoreCase))
			{
				Mode = EWB_AIGateMode::Off;
			}
			else if (Args[1].Equals(TEXT("Forced"), ESearchCase::IgnoreCase))
			{
				Mode = EWB_AIGateMode::Forced;
			}
			EWB_AIGateScope Scope = EWB_AIGateScope::All;
			int32 Team = -1;
			const TArray<AController*> Targets = ResolveBots(Debug, Args.IsValidIndex(2) ? Args[2] : FString(), Scope, Team);
			if (Scope == EWB_AIGateScope::Bot && Targets.IsEmpty())
			{
				UE_LOG(LogTemp, Warning, TEXT("WB.AI.Gate: no field bot named %s."), *Args[2]);
				return;
			}
			const float Value = Args.IsValidIndex(3) ? FCString::Atof(*Args[3]) : 0.f;
			Debug->SetGate(Tag, Mode, Scope, Scope == EWB_AIGateScope::Bot ? Targets[0] : nullptr, Team, Value, FMath::RoundToInt(Value));
		}));

	FAutoConsoleCommandWithWorld GAIResetGatesCommand(
		TEXT("WB.AI.ResetGates"),
		TEXT("Puts every debug switch of the field AI back on Auto."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr)
			{
				Debug->ResetAllGates();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GAIPauseCommand(
		TEXT("WB.AI.Pause"),
		TEXT("Pauses (1, default) or resumes (0) field bots: WB.AI.Pause [Bot|team0|team1|all] [1|0]. A paused bot stands idle and keeps the ball and its object."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
			if (!Debug)
			{
				return;
			}
			EWB_AIGateScope Scope = EWB_AIGateScope::All;
			int32 Team = -1;
			const bool bPause = !Args.IsValidIndex(1) || FCString::Atoi(*Args[1]) != 0;
			for (AController* Bot : ResolveBots(Debug, Args.IsValidIndex(0) ? Args[0] : FString(), Scope, Team))
			{
				Debug->SetBotPaused(Bot, bPause);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GAIStepCommand(
		TEXT("WB.AI.Step"),
		TEXT("Lets a paused field bot take one decision, then pauses it again: WB.AI.Step <Bot|team0|team1|all>."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
			if (!Debug)
			{
				return;
			}
			EWB_AIGateScope Scope = EWB_AIGateScope::All;
			int32 Team = -1;
			for (AController* Bot : ResolveBots(Debug, Args.IsValidIndex(0) ? Args[0] : FString(), Scope, Team))
			{
				Debug->StepBot(Bot);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GAISeedCommand(
		TEXT("WB.AI.Seed"),
		TEXT("Sets the seed of the draws of the field AI: WB.AI.Seed <N>. Same seed, same sequence of draws."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
			if (Debug && Args.IsValidIndex(0))
			{
				Debug->SetSeed(FCString::Atoi(*Args[0]));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GAIDumpCommand(
		TEXT("WB.AI.Dump"),
		TEXT("Writes the decision snapshot, the card and the log of field bots to the Output Log: WB.AI.Dump [Bot|team0|team1|all]."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
			if (!Debug)
			{
				return;
			}
			EWB_AIGateScope Scope = EWB_AIGateScope::All;
			int32 Team = -1;
			for (AController* Bot : ResolveBots(Debug, Args.IsValidIndex(0) ? Args[0] : FString(), Scope, Team))
			{
				const FWB_AIDecisionSnapshot Snapshot = Debug->GetBotSnapshot(Bot);
				const FWB_AIBotCard Card = Debug->GetBotCard(Bot);
				UE_LOG(LogTemp, Display, TEXT("== %s: %s > %s | band %s, task %s, %s, energy %.0f%%%s"), *Card.DisplayName, *Snapshot.ActiveChain, *Snapshot.ActiveTask,
					*StaticEnum<EWB_FieldBand>()->GetNameStringByValue(static_cast<int64>(Card.Band)), *Card.Task, *Card.Mode, Card.Energy * 100.f, Card.bPaused ? TEXT(", PAUSED") : TEXT(""));
				for (const FWB_AIBranchState& Branch : Snapshot.RootBranches)
				{
					UE_LOG(LogTemp, Display, TEXT("   [%s] %s: %s"), *StaticEnum<EWB_AIBranchStatus>()->GetNameStringByValue(static_cast<int64>(Branch.Status)), *Branch.Label, *Branch.Reason);
				}
				UE_LOG(LogTemp, Display, TEXT("%s"), *Debug->ExportBotLogMarkdown(Bot));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GAIGiveObjectCommand(
		TEXT("WB.AI.GiveObject"),
		TEXT("Gives a field bot the nearest free object through the real grab: WB.AI.GiveObject <Bot> [None|ClearPath|Sentinel|DefenseHarass|ScoutHarass] [SizeRank 1-4]."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
			AController* Bot = (Debug && Args.IsValidIndex(0)) ? Debug->FindBotByName(Args[0]) : nullptr;
			if (!Bot)
			{
				UE_LOG(LogTemp, Display, TEXT("WB.AI.GiveObject <Bot> [None|ClearPath|Sentinel|DefenseHarass|ScoutHarass] [SizeRank 1-4]"));
				return;
			}
			const int64 ContextValue = Args.IsValidIndex(1) ? StaticEnum<EWB_ThrowContext>()->GetValueByNameString(Args[1]) : 0;
			const EWB_ThrowContext Context = ContextValue == INDEX_NONE ? EWB_ThrowContext::None : static_cast<EWB_ThrowContext>(ContextValue);
			const int32 SizeRank = Args.IsValidIndex(2) ? FCString::Atoi(*Args[2]) : -1;
			if (!Debug->GiveObjectToBot(Bot, Context, SizeRank))
			{
				UE_LOG(LogTemp, Warning, TEXT("WB.AI.GiveObject: no object given (see the log of the bot)."));
			}
		}));
}
#endif

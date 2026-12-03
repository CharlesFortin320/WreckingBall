#include "AI/Debug/WB_AIDebugSubsystem.h"

#include "AI/FieldPlayer/BT/BTDecorator_WBDebugGate.h"
#include "AI/FieldPlayer/BT/WB_FieldBTNodes.h"
#include "AI/FieldPlayer/WB_FieldPlayerTypes.h"
#include "AI/Team/WB_TeamCoordinatorComponent.h"
#include "AI/WB_SoccerAIController_Base.h"
#include "AI/WB_SoccerAIProfile.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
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
	// Without a profile: a technical buffer of 64 entries.
	return Profile ? FMath::Max(1, Profile->FieldPlayer.DecisionLogSize) : 64;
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
	OnBotsChanged.Broadcast();
}

void UWB_AIDebugSubsystem::UnregisterFieldBot(AController* Bot)
{
	if (Bots.Remove(MakeWeakObjectPtr(Bot)) > 0)
	{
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

FString UWB_AIDebugSubsystem::GetBotDisplayName(const AController* Bot) const
{
	const APawn* Pawn = Bot ? Bot->GetPawn() : nullptr;
	if (!Pawn)
	{
		return GetNameSafe(Bot);
	}
	FString TeamName = FString::Printf(TEXT("Team %d"), TeamOfBot(Bot));
	FWB_TeamDefinition Definition;
	if (UWB_TeamLibrary::GetTeamDefinition(TeamOfBot(Bot), Definition) && !Definition.DisplayName.IsEmpty())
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
	for (AController* Bot : GetFieldBots(-1))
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
	const UBehaviorTree* MainTree = Data->MainTree.Get();
	const UBTCompositeNode* Root = MainTree ? MainTree->RootNode.Get() : nullptr;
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
	if (Data->bStepPending)
	{
		Data->bStepPending = false;
		if (AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot))
		{
			SoccerBot->SetDebugPaused(true);
		}
		Data->bPaused = true;
		OnBotPauseChanged.Broadcast(Bot, true);
	}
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
	const AWB_SoccerAIController_Base* SoccerBot = Cast<AWB_SoccerAIController_Base>(Bot);
	if (const UWB_PlayerCommandComponent* Commands = SoccerBot ? SoccerBot->GetCommands() : nullptr)
	{
		Card.Energy = Commands->GetEnergyPercent();
		Card.bSprintAllowed = !Commands->IsExhausted();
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
		Data.PendingTrigger = EWB_AIEvalTrigger::Debug;
	}
	SoccerBot->SetDebugPaused(bPaused);
	AddLogEntry(Bot, EWB_AILogKind::Debug, bPaused ? TEXT("Paused") : TEXT("Resumed: evaluates again from the root"));
	OnBotPauseChanged.Broadcast(Bot, bPaused);
}

void UWB_AIDebugSubsystem::SetAllBotsPaused(bool bPaused, int32 TeamIndex)
{
	for (AController* Bot : GetFieldBots(TeamIndex))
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
			return Debug->GetFieldBots(-1);
		}
		if (Arg.StartsWith(TEXT("team"), ESearchCase::IgnoreCase))
		{
			OutScope = EWB_AIGateScope::Team;
			OutTeam = FCString::Atoi(*Arg.RightChop(4));
			return Debug->GetFieldBots(OutTeam);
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

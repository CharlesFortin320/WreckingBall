#include "AI/FieldPlayer/BT/BTDecorator_WBDebugGate.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/FieldPlayer/BT/BTDecorator_WBCondition.h"
#include "AI/FieldPlayer/BT/WB_FieldBTUtils.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BTCompositeNode.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "Engine/World.h"

UBTDecorator_WBDebugGate::UBTDecorator_WBDebugGate()
{
	NodeName = TEXT("WB Debug Gate");
	// The gate never aborts by itself: a switch change restarts the tree of the bots (UWB_AIDebugSubsystem::SetGate).
	FlowAbortMode = EBTFlowAbortMode::None;
	bAllowAbortNone = true;
	bAllowAbortLowerPri = false;
	bAllowAbortChildNodes = false;
}

const UBTDecorator_WBDebugGate* UBTDecorator_WBDebugGate::FindGate(const UBTCompositeNode* Parent, int32 ChildIndex)
{
	if (!Parent || !Parent->Children.IsValidIndex(ChildIndex))
	{
		return nullptr;
	}
	for (const UBTDecorator* Decorator : Parent->Children[ChildIndex].Decorators)
	{
		if (const UBTDecorator_WBDebugGate* Gate = Cast<UBTDecorator_WBDebugGate>(Decorator))
		{
			return Gate;
		}
	}
	return nullptr;
}

const UBTDecorator_WBDebugGate* UBTDecorator_WBDebugGate::FindGateOfSibling(const UBTDecorator* Decorator)
{
	return Decorator ? FindGate(Decorator->GetParentNode(), Decorator->GetChildIndex()) : nullptr;
}

EWB_AIGateMode UBTDecorator_WBDebugGate::GetMode(const UBehaviorTreeComponent& OwnerComp) const
{
	const UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
	return Debug ? Debug->QueryGate(BranchTag, OwnerComp.GetAIOwner()) : EWB_AIGateMode::Auto;
}

/**
 * State of the branch Parent->Children[ChildIndex] for the snapshot: every WB condition of the child with the value read, the status and the
 * reason in one line. Shared with UWB_AIDebugSubsystem (declared there): a branch aborted by an observer is not evaluated again by the tree,
 * so the subsystem refreshes the root branches at each decision.
 */
namespace
{
	/** State of one branch from its own switch and conditions only (no look at its siblings). */
	void BuildOwnBranchState(const UBTDecorator_WBDebugGate& Gate, const UBTCompositeNode* Parent, int32 ChildIndex, const UBehaviorTreeComponent& OwnerComp,
		FWB_AIBranchState& OutState);

	/**
	 * A Forced sibling that can run wins over the other children of a Selector: returns it (the first one in order), null when none.
	 * The root branch "Committed action" is never cut: a Dash or a throw already started ends first. Each read of a switch returns at once when no switch is set.
	 */
	const UBTDecorator_WBDebugGate* FindWinningForcedSibling(const UBTDecorator_WBDebugGate& Gate, const UBTCompositeNode* Parent, int32 ChildIndex,
		const UBehaviorTreeComponent& OwnerComp)
	{
		const UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp);
		if (!Debug || !Parent || !Parent->IsA<UBTComposite_Selector>())
		{
			return nullptr;
		}
		static const FGameplayTag CommittedTag = FGameplayTag::RequestGameplayTag(TEXT("AI.Branch.CommittedAction"), false);
		if (!Parent->GetParentNode() && Gate.BranchTag == CommittedTag)
		{
			return nullptr;
		}
		for (int32 Index = 0; Index < Parent->Children.Num(); ++Index)
		{
			const UBTDecorator_WBDebugGate* Sibling = Index != ChildIndex ? UBTDecorator_WBDebugGate::FindGate(Parent, Index) : nullptr;
			if (!Sibling || Sibling->GetMode(OwnerComp) != EWB_AIGateMode::Forced)
			{
				continue;
			}
			FWB_AIBranchState SiblingState;
			BuildOwnBranchState(*Sibling, Parent, Index, OwnerComp, SiblingState);
			if (SiblingState.Status == EWB_AIBranchStatus::Active)
			{
				return Sibling;
			}
		}
		return nullptr;
	}
}

void WBAIDebug_BuildBranchState(const UBTDecorator_WBDebugGate& Gate, const UBTCompositeNode* Parent, int32 ChildIndex, const UBehaviorTreeComponent& OwnerComp,
	FWB_AIBranchState& OutState)
{
	BuildOwnBranchState(Gate, Parent, ChildIndex, OwnerComp, OutState);
	if (OutState.Status != EWB_AIBranchStatus::Cut && OutState.GateMode != EWB_AIGateMode::Forced)
	{
		if (const UBTDecorator_WBDebugGate* Winner = FindWinningForcedSibling(Gate, Parent, ChildIndex, OwnerComp))
		{
			OutState.Status = EWB_AIBranchStatus::Cut;
			OutState.Reason = FString::Printf(TEXT("A forced branch won: %s"), Winner->BranchLabel.IsEmpty() ? *Winner->BranchTag.ToString() : *Winner->BranchLabel);
		}
	}
}

namespace
{
void BuildOwnBranchState(const UBTDecorator_WBDebugGate& Gate, const UBTCompositeNode* Parent, int32 ChildIndex, const UBehaviorTreeComponent& OwnerComp,
	FWB_AIBranchState& OutState)
{
	const EWB_AIGateMode Mode = Gate.GetMode(OwnerComp);
	OutState = FWB_AIBranchState();
	OutState.Tag = Gate.BranchTag;
	OutState.Label = Gate.BranchLabel.IsEmpty() ? Gate.BranchTag.ToString() : Gate.BranchLabel;
	OutState.GateMode = Mode;
	OutState.EvalTime = OwnerComp.GetWorld() ? OwnerComp.GetWorld()->GetTimeSeconds() : 0.0;
	int32 Depth = 0;
	for (const UBTCompositeNode* Node = Parent; Node && Node->GetParentNode(); Node = Node->GetParentNode())
	{
		++Depth;
	}
	OutState.Depth = Depth;

	bool bAllPass = true;
	bool bRequirementFails = false;
	FString FirstFailure;
	if (Parent && Parent->Children.IsValidIndex(ChildIndex))
	{
		for (const UBTDecorator* Decorator : Parent->Children[ChildIndex].Decorators)
		{
			const UBTDecorator_WBCondition* Condition = Cast<UBTDecorator_WBCondition>(Decorator);
			if (!Condition)
			{
				continue;
			}
			FWB_AIConditionReport& Report = OutState.Conditions.AddDefaulted_GetRef();
			if (!Condition->EvaluateCondition(OwnerComp, &Report))
			{
				if (bAllPass)
				{
					FirstFailure = FString::Printf(TEXT("%s (read: %s)"), *Report.Label, *Report.ReadValue);
				}
				bAllPass = false;
				bRequirementFails |= Condition->bExecutionRequirement;
			}
		}
	}

	if (Mode == EWB_AIGateMode::Off)
	{
		OutState.Status = EWB_AIBranchStatus::Cut;
		OutState.Reason = TEXT("Cut by the debug");
	}
	else if (bAllPass)
	{
		OutState.Status = EWB_AIBranchStatus::Active;
		OutState.Reason = Mode == EWB_AIGateMode::Forced ? TEXT("Forced by the debug") : TEXT("Conditions true");
	}
	else if (Mode == EWB_AIGateMode::Forced && !bRequirementFails)
	{
		OutState.Status = EWB_AIBranchStatus::Active;
		OutState.Reason = FString::Printf(TEXT("Forced by the debug (would be false: %s)"), *FirstFailure);
	}
	else
	{
		OutState.Status = EWB_AIBranchStatus::ConditionFalse;
		OutState.Reason = Mode == EWB_AIGateMode::Forced ? FString::Printf(TEXT("Forced, but cannot run: %s"), *FirstFailure) : FirstFailure;
	}
}
}

bool UBTDecorator_WBDebugGate::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const EWB_AIGateMode Mode = GetMode(OwnerComp);

#if !UE_BUILD_SHIPPING
	if (UWB_AIDebugSubsystem* Debug = WBFieldBT::GetDebug(OwnerComp))
	{
		FWB_AIBranchState State;
		WBAIDebug_BuildBranchState(*this, GetParentNode(), GetChildIndex(), OwnerComp, State);
		const UBTCompositeNode* Parent = GetParentNode();
		const int32 RootIndex = (Parent && !Parent->GetParentNode()) ? GetChildIndex() : INDEX_NONE;
		Debug->ReportBranch(OwnerComp.GetAIOwner(), State, RootIndex);
	}
#endif

	if (Mode == EWB_AIGateMode::Off)
	{
		return false;
	}
	// A Forced sibling that can run wins (devis IA champ, lot V test 10): this branch steps aside.
	return Mode == EWB_AIGateMode::Forced || !FindWinningForcedSibling(*this, GetParentNode(), GetChildIndex(), OwnerComp);
}

FString UBTDecorator_WBDebugGate::GetStaticDescription() const
{
	return FString::Printf(TEXT("Debug gate: %s"), BranchTag.IsValid() ? *BranchTag.ToString() : TEXT("(no tag)"));
}

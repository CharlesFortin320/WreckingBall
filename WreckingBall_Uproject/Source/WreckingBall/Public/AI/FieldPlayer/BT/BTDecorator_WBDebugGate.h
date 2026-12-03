#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "BTDecorator_WBDebugGate.generated.h"

class UBTCompositeNode;

/**
 * Debug switch of a branch (devis IA champ, rule 8): put first on every branch of BT_FieldPlayer and BT_Lancer, with the tag of the branch.
 * Off: the branch fails and the bot goes to the next one. Forced: the WB conditions of the branch pass, except those required to run it (the report says why).
 * Auto: no effect. It also writes the state of the branch (conditions, reason in one line) to the decision snapshot of the bot.
 */
UCLASS(meta = (DisplayName = "WB Debug Gate"))
class WRECKINGBALL_API UBTDecorator_WBDebugGate : public UBTDecorator
{
	GENERATED_BODY()

public:
	UBTDecorator_WBDebugGate();

	/** Tag of the branch (AI.Branch.*): its switch in UWB_AIDebugSubsystem and its line in the debug tools. */
	UPROPERTY(EditAnywhere, Category = "Debug", meta = (Categories = "AI.Branch"))
	FGameplayTag BranchTag;

	/** Name of the branch in English, shown by the debug tools (e.g. "Defensive"). */
	UPROPERTY(EditAnywhere, Category = "Debug")
	FString BranchLabel;

	/** Gate decorator of the child ChildIndex of Parent. Null when it has none. */
	static const UBTDecorator_WBDebugGate* FindGate(const UBTCompositeNode* Parent, int32 ChildIndex);

	/** Gate of the branch a decorator is put on (the gate among the decorators of the same child). */
	static const UBTDecorator_WBDebugGate* FindGateOfSibling(const UBTDecorator* Decorator);

	/** Position of the switch of this branch for the bot of OwnerComp. */
	EWB_AIGateMode GetMode(const UBehaviorTreeComponent& OwnerComp) const;

protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual FString GetStaticDescription() const override;
};

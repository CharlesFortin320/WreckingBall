#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Decorators/BTDecorator_BlackboardBase.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "BTDecorator_WBCondition.generated.h"

/** Test of a WB condition on a Blackboard key. Fixed list of the decorator. */
UENUM()
enum class EWB_AICompareOp : uint8
{
	/** Bool key is true. */
	IsTrue UMETA(DisplayName = "== true"),
	/** Bool key is false. */
	IsFalse UMETA(DisplayName = "== false"),
	/** Enum or Int key equals the value. */
	Equal UMETA(DisplayName = "=="),
	/** Enum or Int key differs from the value. */
	NotEqual UMETA(DisplayName = "!="),
	/** Number key is lower than the value. */
	Less UMETA(DisplayName = "<"),
	/** Number key is lower than or equal to the value. */
	LessOrEqual UMETA(DisplayName = "<="),
	/** Number key is greater than the value. */
	Greater UMETA(DisplayName = ">"),
	/** Number key is greater than or equal to the value. */
	GreaterOrEqual UMETA(DisplayName = ">="),
	/** Object key is set. */
	IsSet UMETA(DisplayName = "is set"),
	/** Object key is not set. */
	IsNotSet UMETA(DisplayName = "is not set")
};

/**
 * Condition of a branch of the field AI on one Blackboard key (devis IA champ): bool, enum, int, float or object.
 * It describes itself for the debug (label, value read, value expected, result) and follows the switch of its branch (WB Debug Gate):
 * a Forced branch passes this condition unless bExecutionRequirement. Thresholds come from the AI profile (ProfileValue), never from the tree.
 */
UCLASS(meta = (DisplayName = "WB Condition"))
class WRECKINGBALL_API UBTDecorator_WBCondition : public UBTDecorator_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTDecorator_WBCondition();

	/** Test made on the key. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	EWB_AICompareOp Operation = EWB_AICompareOp::IsTrue;

	/** Enum key: name of the expected value (e.g. Allied, Scout). Resolved on the enum of the key. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	FName EnumValue;

	/** Int key (or enum without EnumValue): expected value. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	int32 IntValue = 0;

	/** Number key: name of the threshold in the FieldPlayer section of the AI profile (e.g. FinishApproachDistance). Empty: FloatValue. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	FName ProfileValue;

	/** Number key without ProfileValue: fixed threshold (technical: 0 for an empty energy). */
	UPROPERTY(EditAnywhere, Category = "Condition")
	float FloatValue = 0.f;

	/** True: the branch cannot run without this condition (e.g. IsCarrier for the Carrier branch): a Forced switch does not pass it. */
	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bExecutionRequirement = false;

	/** Evaluates the condition for OwnerComp, without the switch. OutReport: optional description. */
	bool EvaluateCondition(const UBehaviorTreeComponent& OwnerComp, FWB_AIConditionReport* OutReport) const;

	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual FString GetStaticDescription() const override;

private:
	/** EnumValue resolved on the enum of the key (-1: not resolved, IntValue is used). */
	int32 ResolvedEnumValue = -1;

	FString GetLabel(const UBehaviorTreeComponent* OwnerComp) const;
	FString GetExpectedText(const UBehaviorTreeComponent* OwnerComp) const;
};

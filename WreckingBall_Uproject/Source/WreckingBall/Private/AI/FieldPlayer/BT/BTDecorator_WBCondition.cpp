#include "AI/FieldPlayer/BT/BTDecorator_WBCondition.h"

#include "AI/FieldPlayer/BT/BTDecorator_WBDebugGate.h"
#include "AI/FieldPlayer/BT/WB_FieldBTUtils.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Int.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"

namespace
{
	const TCHAR* OpText(EWB_AICompareOp Op)
	{
		switch (Op)
		{
		case EWB_AICompareOp::IsTrue:         return TEXT("== true");
		case EWB_AICompareOp::IsFalse:        return TEXT("== false");
		case EWB_AICompareOp::Equal:          return TEXT("==");
		case EWB_AICompareOp::NotEqual:       return TEXT("!=");
		case EWB_AICompareOp::Less:           return TEXT("<");
		case EWB_AICompareOp::LessOrEqual:    return TEXT("<=");
		case EWB_AICompareOp::Greater:        return TEXT(">");
		case EWB_AICompareOp::GreaterOrEqual: return TEXT(">=");
		case EWB_AICompareOp::IsSet:          return TEXT("is set");
		case EWB_AICompareOp::IsNotSet:       return TEXT("is not set");
		default:                              return TEXT("?");
		}
	}

	const UEnum* KeyEnum(const UBlackboardComponent* Blackboard, FBlackboard::FKey KeyID)
	{
		const UBlackboardData* Asset = Blackboard ? Blackboard->GetBlackboardAsset() : nullptr;
		const FBlackboardEntry* Entry = Asset ? Asset->GetKey(KeyID) : nullptr;
		const UBlackboardKeyType_Enum* EnumType = Entry ? Cast<UBlackboardKeyType_Enum>(Entry->KeyType) : nullptr;
		return EnumType ? EnumType->EnumType.Get() : nullptr;
	}

	FString EnumText(const UEnum* Enum, int32 Value)
	{
		return Enum ? Enum->GetNameStringByValue(Value) : FString::FromInt(Value);
	}
}

UBTDecorator_WBCondition::UBTDecorator_WBCondition()
{
	NodeName = TEXT("WB Condition");
}

void UBTDecorator_WBCondition::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);
	ResolvedEnumValue = -1;
	if (EnumValue.IsNone() || !Asset.BlackboardAsset)
	{
		return;
	}
	const FBlackboardEntry* Entry = Asset.BlackboardAsset->GetKey(BlackboardKey.GetSelectedKeyID());
	const UBlackboardKeyType_Enum* EnumType = Entry ? Cast<UBlackboardKeyType_Enum>(Entry->KeyType) : nullptr;
	if (EnumType && EnumType->EnumType)
	{
		const int64 Value = EnumType->EnumType->GetValueByNameString(EnumValue.ToString());
		if (Value != INDEX_NONE)
		{
			ResolvedEnumValue = static_cast<int32>(Value);
			return;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("%s (%s): enum value %s not found on key %s."), *GetNodeName(), *Asset.GetName(), *EnumValue.ToString(), *BlackboardKey.SelectedKeyName.ToString());
}

FString UBTDecorator_WBCondition::GetLabel(const UBehaviorTreeComponent* OwnerComp) const
{
	const bool bHasValue = Operation != EWB_AICompareOp::IsSet && Operation != EWB_AICompareOp::IsNotSet;
	return bHasValue
		? FString::Printf(TEXT("%s %s %s"), *BlackboardKey.SelectedKeyName.ToString(), OpText(Operation == EWB_AICompareOp::IsTrue || Operation == EWB_AICompareOp::IsFalse ? EWB_AICompareOp::Equal : Operation), *GetExpectedText(OwnerComp))
		: FString::Printf(TEXT("%s %s"), *BlackboardKey.SelectedKeyName.ToString(), OpText(Operation));
}

FString UBTDecorator_WBCondition::GetExpectedText(const UBehaviorTreeComponent* OwnerComp) const
{
	switch (Operation)
	{
	case EWB_AICompareOp::IsTrue:   return TEXT("true");
	case EWB_AICompareOp::IsFalse:  return TEXT("false");
	case EWB_AICompareOp::IsSet:    return TEXT("set");
	case EWB_AICompareOp::IsNotSet: return TEXT("none");
	case EWB_AICompareOp::Equal:
	case EWB_AICompareOp::NotEqual:
		return EnumValue.IsNone() ? FString::FromInt(IntValue) : EnumValue.ToString();
	default:
		break;
	}
	float Threshold = FloatValue;
	if (!ProfileValue.IsNone())
	{
		if (OwnerComp && WBFieldBT::ReadSetting(*OwnerComp, ProfileValue, Threshold))
		{
			return FString::Printf(TEXT("%s (%s)"), *FString::SanitizeFloat(Threshold), *ProfileValue.ToString());
		}
		return ProfileValue.ToString();
	}
	return FString::SanitizeFloat(Threshold);
}

bool UBTDecorator_WBCondition::EvaluateCondition(const UBehaviorTreeComponent& OwnerComp, FWB_AIConditionReport* OutReport) const
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	const FBlackboard::FKey KeyID = BlackboardKey.GetSelectedKeyID();
	bool bResult = false;
	FString Read = TEXT("?");
	if (!Blackboard || KeyID == FBlackboard::InvalidKey)
	{
		Read = TEXT("no key");
	}
	else
	{
		const TSubclassOf<UBlackboardKeyType> KeyType = BlackboardKey.SelectedKeyType;
		if (KeyType == UBlackboardKeyType_Bool::StaticClass())
		{
			const bool bValue = Blackboard->GetValue<UBlackboardKeyType_Bool>(KeyID);
			Read = bValue ? TEXT("true") : TEXT("false");
			bResult = Operation == EWB_AICompareOp::IsFalse ? !bValue : bValue;
		}
		else if (KeyType == UBlackboardKeyType_Enum::StaticClass() || KeyType == UBlackboardKeyType_Int::StaticClass())
		{
			const bool bEnum = KeyType == UBlackboardKeyType_Enum::StaticClass();
			const int32 Value = bEnum ? static_cast<int32>(Blackboard->GetValue<UBlackboardKeyType_Enum>(KeyID)) : Blackboard->GetValue<UBlackboardKeyType_Int>(KeyID);
			const int32 Expected = ResolvedEnumValue >= 0 ? ResolvedEnumValue : IntValue;
			Read = bEnum ? EnumText(KeyEnum(Blackboard, KeyID), Value) : FString::FromInt(Value);
			switch (Operation)
			{
			case EWB_AICompareOp::NotEqual:       bResult = Value != Expected; break;
			case EWB_AICompareOp::Less:           bResult = Value < Expected; break;
			case EWB_AICompareOp::LessOrEqual:    bResult = Value <= Expected; break;
			case EWB_AICompareOp::Greater:        bResult = Value > Expected; break;
			case EWB_AICompareOp::GreaterOrEqual: bResult = Value >= Expected; break;
			default:                              bResult = Value == Expected; break;
			}
		}
		else if (KeyType == UBlackboardKeyType_Float::StaticClass())
		{
			const float Value = Blackboard->GetValue<UBlackboardKeyType_Float>(KeyID);
			float Threshold = FloatValue;
			if (!ProfileValue.IsNone() && !WBFieldBT::ReadSetting(OwnerComp, ProfileValue, Threshold))
			{
				// No silent fallback: an unknown setting makes the condition false.
				Read = FString::Printf(TEXT("%s (setting %s missing)"), *FString::SanitizeFloat(Value), *ProfileValue.ToString());
				if (OutReport)
				{
					OutReport->Label = GetLabel(&OwnerComp);
					OutReport->ReadValue = Read;
					OutReport->ExpectedValue = ProfileValue.ToString();
					OutReport->bPassed = false;
				}
				return false;
			}
			Read = FString::SanitizeFloat(Value);
			switch (Operation)
			{
			case EWB_AICompareOp::Less:           bResult = Value < Threshold; break;
			case EWB_AICompareOp::LessOrEqual:    bResult = Value <= Threshold; break;
			case EWB_AICompareOp::Greater:        bResult = Value > Threshold; break;
			case EWB_AICompareOp::GreaterOrEqual: bResult = Value >= Threshold; break;
			case EWB_AICompareOp::NotEqual:       bResult = !FMath::IsNearlyEqual(Value, Threshold); break;
			default:                              bResult = FMath::IsNearlyEqual(Value, Threshold); break;
			}
		}
		else if (KeyType == UBlackboardKeyType_Object::StaticClass())
		{
			const UObject* Value = Blackboard->GetValue<UBlackboardKeyType_Object>(KeyID);
			Read = Value ? Value->GetName() : TEXT("none");
			bResult = Operation == EWB_AICompareOp::IsNotSet ? Value == nullptr : Value != nullptr;
		}
		else
		{
			// Vector and other keys: set or not.
			bResult = Blackboard->IsVectorValueSet(KeyID);
			Read = bResult ? TEXT("set") : TEXT("none");
			if (Operation == EWB_AICompareOp::IsNotSet)
			{
				bResult = !bResult;
			}
		}
	}
	if (OutReport)
	{
		OutReport->Label = GetLabel(&OwnerComp);
		OutReport->ReadValue = Read;
		OutReport->ExpectedValue = GetExpectedText(&OwnerComp);
		OutReport->bPassed = bResult;
	}
	return bResult;
}

bool UBTDecorator_WBCondition::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	// A Forced branch passes its conditions, except those it needs to run.
	if (!bExecutionRequirement)
	{
		const UBTDecorator_WBDebugGate* Gate = UBTDecorator_WBDebugGate::FindGateOfSibling(this);
		if (Gate && Gate->GetMode(OwnerComp) == EWB_AIGateMode::Forced)
		{
			return true;
		}
	}
	return EvaluateCondition(OwnerComp, nullptr);
}

FString UBTDecorator_WBCondition::GetStaticDescription() const
{
	return FString::Printf(TEXT("%s%s"), *GetLabel(nullptr), bExecutionRequirement ? TEXT(" (required)") : TEXT(""));
}

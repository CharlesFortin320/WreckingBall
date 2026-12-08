#include "Ball/Type/WB_BallSelectionSubsystem.h"

#include "Ball/Type/WB_BallType.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UWB_BallSelectionSubsystem* UWB_BallSelectionSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UWB_BallSelectionSubsystem>() : nullptr;
}

void UWB_BallSelectionSubsystem::StoreSlotBallType(const UObject* WorldContextObject, int32 SlotIndex, UWB_BallType* BallType)
{
	UWB_BallSelectionSubsystem* Subsystem = Get(WorldContextObject);
	if (!Subsystem || SlotIndex < 0)
	{
		return;
	}
	if (!Subsystem->SlotBallTypes.IsValidIndex(SlotIndex))
	{
		Subsystem->SlotBallTypes.SetNum(SlotIndex + 1);
	}
	Subsystem->SlotBallTypes[SlotIndex] = BallType;
}

void UWB_BallSelectionSubsystem::ClearSlotBallType(const UObject* WorldContextObject, int32 SlotIndex)
{
	UWB_BallSelectionSubsystem* Subsystem = Get(WorldContextObject);
	if (Subsystem && Subsystem->SlotBallTypes.IsValidIndex(SlotIndex))
	{
		Subsystem->SlotBallTypes[SlotIndex] = nullptr;
	}
}

UWB_BallType* UWB_BallSelectionSubsystem::GetBallTypeOfSlot(const UObject* WorldContextObject, int32 SlotIndex)
{
	const UWB_BallSelectionSubsystem* Subsystem = Get(WorldContextObject);
	return Subsystem && Subsystem->SlotBallTypes.IsValidIndex(SlotIndex) ? Subsystem->SlotBallTypes[SlotIndex].Get() : nullptr;
}

void UWB_BallSelectionSubsystem::ResetSlotBallTypes(const UObject* WorldContextObject)
{
	if (UWB_BallSelectionSubsystem* Subsystem = Get(WorldContextObject))
	{
		Subsystem->SlotBallTypes.Reset();
	}
}

UWB_BallType* UWB_BallSelectionSubsystem::PickMatchBallType(const UObject* WorldContextObject)
{
	const UWB_BallSelectionSubsystem* Subsystem = Get(WorldContextObject);
	if (!Subsystem)
	{
		return nullptr;
	}
	TArray<UWB_BallType*> Chosen;
	for (const TObjectPtr<UWB_BallType>& BallType : Subsystem->SlotBallTypes)
	{
		if (BallType)
		{
			Chosen.Add(BallType.Get());
		}
	}
	return Chosen.Num() > 0 ? Chosen[FMath::RandRange(0, Chosen.Num() - 1)] : nullptr;
}

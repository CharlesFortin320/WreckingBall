#include "UI/Motion/WB_MotionSet.h"

#include "Blueprint/UserWidget.h"
#include "Math/RandomStream.h"
#include "Sound/SoundBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_MotionSet)

namespace
{
	/** Chance of a version, zero when it has no widget. */
	float GetDrawWeight(const FWB_MotionVariant& Variant)
	{
		return Variant.Widget ? FMath::Max(Variant.Weight, 0.f) : 0.f;
	}
}

bool UWB_MotionSet::HasVariants(FGameplayTag Group) const
{
	const FWB_MotionGroup* Found = Groups.Find(Group);
	return Found && Found->Variants.ContainsByPredicate([](const FWB_MotionVariant& Variant) { return GetDrawWeight(Variant) > 0.f; });
}

bool UWB_MotionSet::PickVariant(FGameplayTag Group, int32 Seed, int32 PreviousIndex, FWB_MotionVariant& OutVariant, int32& OutIndex) const
{
	OutVariant = FWB_MotionVariant();
	OutIndex = INDEX_NONE;
	const FWB_MotionGroup* Found = Groups.Find(Group);
	if (!Found)
	{
		return false;
	}

	TArray<int32> Candidates;
	for (int32 i = 0; i < Found->Variants.Num(); ++i)
	{
		if (GetDrawWeight(Found->Variants[i]) > 0.f)
		{
			Candidates.Add(i);
		}
	}
	if (Found->bAvoidRepeat && Candidates.Num() > 1)
	{
		Candidates.Remove(PreviousIndex);
	}
	if (Candidates.IsEmpty())
	{
		return false;
	}

	float TotalWeight = 0.f;
	for (const int32 Index : Candidates)
	{
		TotalWeight += GetDrawWeight(Found->Variants[Index]);
	}
	const FRandomStream Stream(Seed);
	float Roll = Stream.FRandRange(0.f, TotalWeight);
	OutIndex = Candidates.Last();
	for (const int32 Index : Candidates)
	{
		Roll -= GetDrawWeight(Found->Variants[Index]);
		if (Roll <= 0.f)
		{
			OutIndex = Index;
			break;
		}
	}
	OutVariant = Found->Variants[OutIndex];
	return true;
}

bool UWB_MotionSet::GetVariant(FGameplayTag Group, int32 Index, FWB_MotionVariant& OutVariant) const
{
	OutVariant = FWB_MotionVariant();
	const FWB_MotionGroup* Found = Groups.Find(Group);
	if (!Found || !Found->Variants.IsValidIndex(Index) || GetDrawWeight(Found->Variants[Index]) <= 0.f)
	{
		return false;
	}
	OutVariant = Found->Variants[Index];
	return true;
}

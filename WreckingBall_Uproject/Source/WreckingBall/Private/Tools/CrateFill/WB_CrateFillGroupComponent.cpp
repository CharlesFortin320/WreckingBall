#include "Tools/CrateFill/WB_CrateFillGroupComponent.h"

#include "Components/ChildActorComponent.h"
#include "GameFramework/Actor.h"
#include "Tools/CrateFill/WB_CrateFillComponent.h"

UWB_CrateFillGroupComponent::UWB_CrateFillGroupComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UWB_CrateFillComposition* UWB_CrateFillGroupComponent::FindOverride(FName Crate, bool& bOutFound, bool& bOutFromLevel) const
{
	for (const bool bLevel : {true, false})
	{
		const TArray<FWB_CrateFillOverride>& Overrides = bLevel ? LevelOverrides : AssemblyOverrides;
		if (const FWB_CrateFillOverride* Override = Overrides.FindByPredicate([Crate](const FWB_CrateFillOverride& Entry) { return Entry.Crate == Crate; }))
		{
			bOutFound = true;
			bOutFromLevel = bLevel;
			return Override->Composition;
		}
	}
	bOutFound = false;
	bOutFromLevel = false;
	return nullptr;
}

void UWB_CrateFillGroupComponent::RefreshCrates()
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	TInlineComponentArray<UChildActorComponent*> Slots;
	Owner->GetComponents(Slots);
	for (const UChildActorComponent* Slot : Slots)
	{
		const AActor* Crate = Slot->GetChildActor();
		if (UWB_CrateFillComponent* Fill = Crate ? Crate->FindComponentByClass<UWB_CrateFillComponent>() : nullptr)
		{
			Fill->RebuildFill();
		}
	}
}

void UWB_CrateFillGroupComponent::OnRegister()
{
	Super::OnRegister();
	// The crates may be spawned before this component exists: they read their override again now.
	RefreshCrates();
}

#if WITH_EDITOR
void UWB_CrateFillGroupComponent::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	RefreshCrates();
}
#endif

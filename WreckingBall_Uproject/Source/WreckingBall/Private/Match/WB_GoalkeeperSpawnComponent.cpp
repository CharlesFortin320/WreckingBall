#include "Match/WB_GoalkeeperSpawnComponent.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Match/WB_TeamGoalComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBGoalkeeperSpawn, Log, All);

TArray<TWeakObjectPtr<UWB_GoalkeeperSpawnComponent>> UWB_GoalkeeperSpawnComponent::Registry;

UWB_GoalkeeperSpawnComponent::UWB_GoalkeeperSpawnComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanEverAffectNavigation(false);
	bHiddenInGame = true;
	ArrowSize = 1.5f;
}

void UWB_GoalkeeperSpawnComponent::OnRegister()
{
	Super::OnRegister();
	Registry.AddUnique(this);
}

void UWB_GoalkeeperSpawnComponent::OnUnregister()
{
	Registry.RemoveAll([this](const TWeakObjectPtr<UWB_GoalkeeperSpawnComponent>& Spawn) { return !Spawn.IsValid() || Spawn.Get() == this; });
	Super::OnUnregister();
}

int32 UWB_GoalkeeperSpawnComponent::GetDefendingTeamIndex() const
{
	const AActor* Owner = GetOwner();
	const UWB_TeamGoalComponent* Goal = Owner ? Owner->FindComponentByClass<UWB_TeamGoalComponent>() : nullptr;
	return Goal ? Goal->DefendingTeamIndex : -1;
}

UWB_GoalkeeperSpawnComponent* UWB_GoalkeeperSpawnComponent::FindForTeam(const UObject* WorldContextObject, int32 TeamIndex)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World || TeamIndex < 0)
	{
		return nullptr;
	}
	UWB_GoalkeeperSpawnComponent* Found = nullptr;
	for (const TWeakObjectPtr<UWB_GoalkeeperSpawnComponent>& Spawn : Registry)
	{
		if (!Spawn.IsValid() || Spawn->GetWorld() != World || Spawn->GetDefendingTeamIndex() != TeamIndex)
		{
			continue;
		}
		if (!Found)
		{
			Found = Spawn.Get();
		}
		else
		{
			UE_LOG(LogWBGoalkeeperSpawn, Warning, TEXT("Several goalkeeper spawns for team %d (%s, %s): the first one is used."), TeamIndex,
				*GetNameSafe(Found->GetOwner()), *GetNameSafe(Spawn->GetOwner()));
		}
	}
	return Found;
}

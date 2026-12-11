#include "Ball/Spawn/WB_BallSpawnComponent.h"

#include "Ball/Type/WB_BallType.h"
#include "Ball/WB_BallPossessionSubsystem.h"
#include "Debug/WB_DebugTextSubsystem.h"
#include "Engine/World.h"
#include "Match/Roster/WB_TeamSpawnPoint.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Session/WB_GameMode_Base.h"

AActor* UWB_BallSpawnComponent::SpawnMatchBall()
{
	// The session GameMode is the only place that decides the ball of the match (hub choices, or Legacy menu slots).
	const AWB_GameMode_Base* SessionGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWB_GameMode_Base>() : nullptr;
	const UWB_BallType* BallType = SessionGameMode ? SessionGameMode->PickMatchBallType() : nullptr;
	if (!BallType)
	{
		BallType = DefaultBallType;
	}
	if (!BallType)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_BallSpawnComponent (%s): no ball chosen by the players and no DefaultBallType: no match ball."), *GetNameSafe(GetOwner()));
		return nullptr;
	}
	return SpawnBall(BallType, ESpawnActorCollisionHandlingMethod::Undefined);
}

void UWB_BallSpawnComponent::DebugCycleBall()
{
	const int32 Count = DebugBallTypes.Num();
	if (Count == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_BallSpawnComponent (%s): DebugBallTypes is empty: nothing to cycle."), *GetNameSafe(GetOwner()));
		return;
	}

	// Find which debug ball is in play, then remove the balls in play (the holder drops it first).
	TArray<AActor*> Balls;
	UWB_BallPossessionSubsystem::GetRegisteredBalls(this, Balls);
	for (AActor* Ball : Balls)
	{
		if (!Ball)
		{
			continue;
		}
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const UWB_BallType* BallType = DebugBallTypes[Index];
			const UClass* BallClass = BallType ? BallType->BallClass.LoadSynchronous() : nullptr;
			if (BallClass && Ball->GetClass()->IsChildOf(BallClass))
			{
				DebugBallIndex = Index;
			}
		}
		if (AActor* Possessor = UWB_BallPossessionSubsystem::GetBallPossessor(this, Ball))
		{
			if (UWB_PlayerCommandComponent* Command = Possessor->FindComponentByClass<UWB_PlayerCommandComponent>())
			{
				Command->Drop();
			}
		}
		Ball->Destroy();
	}

	DebugBallIndex = (DebugBallIndex + 1) % Count;
	const UWB_BallType* NextType = DebugBallTypes[DebugBallIndex];
	if (!NextType)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_BallSpawnComponent (%s): DebugBallTypes[%d] is empty."), *GetNameSafe(GetOwner()), DebugBallIndex);
		return;
	}
	if (AActor* Ball = SpawnBall(NextType, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn))
	{
		UWB_DebugTextSubsystem::DrawDebugText(this, FVector::ZeroVector, NextType->DisplayName.ToString(), Ball, FLinearColor::White, DebugLabelDuration);
	}
}

AActor* UWB_BallSpawnComponent::SpawnBall(const UWB_BallType* BallType, ESpawnActorCollisionHandlingMethod CollisionHandling)
{
	UClass* BallClass = BallType->BallClass.LoadSynchronous();
	UWorld* World = GetWorld();
	if (!BallClass || !World)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_BallSpawnComponent (%s): ball type %s has no BallClass: no ball."), *GetNameSafe(GetOwner()), *GetNameSafe(BallType));
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.SpawnCollisionHandlingOverride = CollisionHandling;
	const FVector Location = AWB_TeamSpawnPoint::GetKickoffBallLocation(this, -1);
	AActor* Ball = World->SpawnActor<AActor>(BallClass, Location, FRotator::ZeroRotator, Params);
	if (!Ball)
	{
		UE_LOG(LogTemp, Warning, TEXT("WB_BallSpawnComponent (%s): %s could not spawn at the kickoff spot."), *GetNameSafe(GetOwner()), *GetNameSafe(BallClass));
		return nullptr;
	}
	AWB_TeamSpawnPoint::PlaceOnFloor(Ball);
	OnBallSpawned.Broadcast(Ball);
	return Ball;
}

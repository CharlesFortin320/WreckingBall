#include "Match/WB_TeamLibrary.h"

#include "AIController.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Match/WB_MatchScoreInterface.h"
#include "Session/WB_GameState_Base.h"
#include "Session/WB_PlayerState.h"
#include "Player/Hit/WB_PlayerHitComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBTeam, Log, All);

AWB_PlayerState* UWB_TeamLibrary::GetWBPlayerState(const AActor* Actor)
{
	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		return Pawn->GetPlayerState<AWB_PlayerState>();
	}
	if (const AController* Controller = Cast<AController>(Actor))
	{
		return Controller->GetPlayerState<AWB_PlayerState>();
	}
	return const_cast<AWB_PlayerState*>(Cast<AWB_PlayerState>(Actor));
}

int32 UWB_TeamLibrary::GetTeamOf(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return -1;
	}
	if (const AWB_PlayerState* PlayerState = GetWBPlayerState(Actor))
	{
		return PlayerState->GetTeam();
	}

	// A pawn driven by a bot (no PlayerState), or a bot controller: the copy kept by the pawn.
	const AActor* PawnActor = Actor;
	if (const AController* Controller = Cast<AController>(Actor))
	{
		PawnActor = Controller->GetPawn();
	}
	const UWB_PlayerHitComponent* Hit = PawnActor ? PawnActor->FindComponentByClass<UWB_PlayerHitComponent>() : nullptr;
	return Hit ? Hit->TeamIndex : -1;
}

bool UWB_TeamLibrary::AreTeammates(const AActor* A, const AActor* B)
{
	if (!A || !B || A == B)
	{
		return false;
	}
	const int32 TeamA = GetTeamOf(A);
	return TeamA >= 0 && TeamA == GetTeamOf(B);
}

bool UWB_TeamLibrary::IsHumanControlled(const APawn* Pawn)
{
	return Pawn && Cast<APlayerController>(Pawn->GetController()) != nullptr;
}

APawn* UWB_TeamLibrary::FindDirectionalAlly(const APawn* From, FVector Direction, bool bOnlyAIControlled, bool bExcludeGoalkeeper, float GoalkeeperPenalty, bool bAnyTeamHumansOnly)
{
	UWorld* World = From ? From->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	const UWB_TeamRosterComponent* Roster = (bExcludeGoalkeeper || GoalkeeperPenalty > 0.f) ? UWB_TeamRosterComponent::GetTeamRoster(From) : nullptr;

	Direction.Z = 0.f;
	// Below this size the stick is at rest. Technical value (input vectors are 0..1).
	const bool bHasDirection = Direction.Normalize(0.01f);
	const FVector FromLocation = From->GetActorLocation();

	APawn* Best = nullptr;
	float BestDot = -2.f;
	float BestDistance = TNumericLimits<float>::Max();
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Candidate = *It;
		if (Candidate == From)
		{
			continue;
		}
		if (bAnyTeamHumansOnly ? !IsHumanControlled(Candidate) : !AreTeammates(From, Candidate))
		{
			continue;
		}
		if (bOnlyAIControlled && !Cast<AAIController>(Candidate->GetController()))
		{
			continue;
		}
		const bool bGoalkeeper = Roster && Roster->IsGoalkeeper(Candidate);
		if (bGoalkeeper && bExcludeGoalkeeper)
		{
			continue;
		}

		FVector ToCandidate = Candidate->GetActorLocation() - FromLocation;
		ToCandidate.Z = 0.f;
		const float Distance = ToCandidate.Size();
		// Angles closer than this count as a tie (about 3 degrees). Technical value.
		constexpr float DotTie = 0.0015f;
		float Dot = bHasDirection && Distance > KINDA_SMALL_NUMBER ? FVector::DotProduct(ToCandidate / Distance, Direction) : 1.f;
		const bool bPenalized = bGoalkeeper && GoalkeeperPenalty > 0.f;
		if (bPenalized)
		{
			Dot -= GoalkeeperPenalty;
		}

		bool bBetter;
		if (bHasDirection)
		{
			bBetter = Dot > BestDot + DotTie || (FMath::Abs(Dot - BestDot) <= DotTie && Distance < BestDistance);
		}
		else
		{
			// Stick at rest: the nearest, a penalized goalkeeper only when nobody else is found.
			const bool bBestPenalized = Best && BestDot < 1.f;
			bBetter = !Best || (bBestPenalized && !bPenalized) || (bBestPenalized == bPenalized && Distance < BestDistance);
		}
		if (bBetter)
		{
			Best = Candidate;
			BestDot = Dot;
			BestDistance = Distance;
		}
	}
	return Best;
}

const UWB_TeamDefinitionData* UWB_TeamLibrary::GetTeamDefinitions()
{
	const UWB_TeamDeveloperSettings* Settings = GetDefault<UWB_TeamDeveloperSettings>();
	const UWB_TeamDefinitionData* Data = Settings ? Settings->TeamDefinitions.LoadSynchronous() : nullptr;
	if (!Data)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBTeam, Warning, TEXT("No team definitions: set Project Settings > Game > Wrecking Ball Teams > Team Definitions (DA_TeamDefinitions)."));
		}
	}
	return Data;
}

bool UWB_TeamLibrary::GetTeamDefinition(const UObject* WorldContextObject, int32 TeamIndex, FWB_TeamDefinition& OutDefinition)
{
	const UWB_TeamDefinitionData* Data = GetTeamDefinitions();
	if (!Data)
	{
		OutDefinition = FWB_TeamDefinition();
		return false;
	}
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const AWB_GameState_Base* SessionState = World ? World->GetGameState<AWB_GameState_Base>() : nullptr;
	if (SessionState && SessionState->GetTeamColors().IsValidIndex(TeamIndex) && Data->ChoosableTeams.IsValidIndex(SessionState->GetTeamColors()[TeamIndex]))
	{
		OutDefinition = Data->ChoosableTeams[SessionState->GetTeamColors()[TeamIndex]];
		return true;
	}
	return Data->FindTeamDefinition(TeamIndex, OutDefinition);
}

int32 UWB_TeamLibrary::GetLeadingTeam(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	AGameModeBase* GameMode = World ? World->GetAuthGameMode() : nullptr;
	if (!GameMode || !GameMode->GetClass()->ImplementsInterface(UWB_MatchScoreInterface::StaticClass()))
	{
		UE_LOG(LogWBTeam, Warning, TEXT("GetLeadingTeam: the GameMode %s does not implement WB_MatchScoreInterface, no winner."), *GetNameSafe(GameMode));
		return -1;
	}
	const int32 Score0 = IWB_MatchScoreInterface::Execute_GetTeamScore(GameMode, 0);
	const int32 Score1 = IWB_MatchScoreInterface::Execute_GetTeamScore(GameMode, 1);
	return Score0 == Score1 ? -1 : (Score0 > Score1 ? 0 : 1);
}

bool UWB_TeamLibrary::IsWorldTearingDown(const UObject* WorldContextObject)
{
	// ReturnNull: no log, a missing world during teardown is expected.
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return !World || World->bIsTearingDown;
}

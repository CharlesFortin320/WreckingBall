// Field players of the 4v4 (devis IA champ, lots 2 and 3): the team coordinator decides bands, zones, tasks, targets, tokens and the wall memory,
// measures through the debug switches, and writes the Blackboard keys of each field bot. No tick: events, a light timer and a slow timer.

#include "AI/Team/WB_TeamCoordinatorComponent.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/Debug/WB_AIDebugTags.h"
#include "AI/FieldPlayer/WB_FieldAIMeasureLibrary.h"
#include "AI/WB_SoccerAIController_Base.h"
#include "AI/WB_SoccerAIProfile.h"
#include "Ball/WB_BallPossessionSubsystem.h"
#include "AI/FieldPlayer/BT/WB_FieldBTNodes.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Match/FieldLayout/WB_FieldLayout.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Match/WB_TeamGoalComponent.h"
#include "Match/WB_TeamLibrary.h"
#include "Player/Command/WB_PlayerCommandComponent.h"
#include "Player/Dash/WB_PlayerDashProfile.h"
#include "Player/Pass/WB_PassProfile.h"
#include "Player/State/WB_PlayerStateComponent.h"
#include "TimerManager.h"

namespace
{
	AWB_SoccerAIController_Base* FieldBotOf(const APawn* Pawn)
	{
		AWB_SoccerAIController_Base* Bot = Pawn ? Cast<AWB_SoccerAIController_Base>(Pawn->GetController()) : nullptr;
		return (Bot && Bot->IsUsingFieldPlayerTree()) ? Bot : nullptr;
	}

	const TCHAR* BandText(EWB_FieldBand Band)
	{
		switch (Band)
		{
		case EWB_FieldBand::Upper:  return TEXT("Upper");
		case EWB_FieldBand::Center: return TEXT("Center");
		case EWB_FieldBand::Lower:  return TEXT("Lower");
		default:                    return TEXT("none");
		}
	}

	const TCHAR* TaskText(EWB_OffensiveTask Task)
	{
		return Task == EWB_OffensiveTask::Scout ? TEXT("Scout") : (Task == EWB_OffensiveTask::Support ? TEXT("Support") : TEXT("none"));
	}

	const TCHAR* TaskText(EWB_DefensiveTask Task)
	{
		return Task == EWB_DefensiveTask::Sentinel ? TEXT("Sentinel") : (Task == EWB_DefensiveTask::Blocker ? TEXT("Blocker") : TEXT("none"));
	}

	/** Large distance used as the neutral value of a distance measure (no target): technical. */
	constexpr float FarDistance = 1.0e6f;
}

// ---- Start and events ----

void UWB_TeamCoordinatorComponent::NotifyKickoffGo(const UObject* WorldContextObject)
{
	for (int32 Team = 0; Team < 2; ++Team)
	{
		if (UWB_TeamCoordinatorComponent* Coordinator = GetTeamCoordinator(WorldContextObject, Team))
		{
			Coordinator->StartKickoff();
		}
	}
}

void UWB_TeamCoordinatorComponent::RegisterFieldBot(AWB_SoccerAIController_Base* Bot)
{
	if (!Bot || !AIProfile)
	{
		return;
	}
	FieldBots.AddUnique(Bot);
	StartFieldPlayers();
	bOffenseReassignPending = true;
	UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
}

void UWB_TeamCoordinatorComponent::UnregisterFieldBot(AWB_SoccerAIController_Base* Bot)
{
	FieldBots.Remove(Bot);
	if (Bot)
	{
		ReleaseDestructionToken(Bot->GetPawn());
	}
	if (FieldBots.IsEmpty())
	{
		StopFieldPlayers();
	}
}

void UWB_TeamCoordinatorComponent::StartFieldPlayers()
{
	if (bFieldStarted || !AIProfile)
	{
		return;
	}
	bFieldStarted = true;
	const FWB_FieldPlayerAISettings& Settings = AIProfile->FieldPlayer;
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.SetTimer(LightTimer, this, &UWB_TeamCoordinatorComponent::HandleLightTimer, Settings.LightTimerInterval, true);
	Timers.SetTimer(SlowTimer, this, &UWB_TeamCoordinatorComponent::HandleSlowTimer, Settings.SlowTimerInterval, true);

	if (AWB_FieldLayout* Layout = AWB_FieldLayout::GetFieldLayout(this))
	{
		Layout->OnCharacterZoneChanged.AddUniqueDynamic(this, &UWB_TeamCoordinatorComponent::HandleCharacterZoneChanged);
		BoundFieldLayout = Layout;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("%s (team %d): no field layout (BP_FieldLayout) in the map: no band and no zone for the field bots."), *GetName(), TeamIndex);
	}
}

void UWB_TeamCoordinatorComponent::StopFieldPlayers()
{
	if (!bFieldStarted)
	{
		return;
	}
	bFieldStarted = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LightTimer);
		World->GetTimerManager().ClearTimer(SlowTimer);
	}
	if (AWB_FieldLayout* Layout = Cast<AWB_FieldLayout>(BoundFieldLayout.Get()))
	{
		Layout->OnCharacterZoneChanged.RemoveDynamic(this, &UWB_TeamCoordinatorComponent::HandleCharacterZoneChanged);
	}
	BoundFieldLayout.Reset();
	for (const TWeakObjectPtr<UObject>& Bound : BoundCommandComponents)
	{
		if (UWB_PlayerCommandComponent* Commands = Cast<UWB_PlayerCommandComponent>(Bound.Get()))
		{
			Commands->OnPassCommand.RemoveDynamic(this, &UWB_TeamCoordinatorComponent::HandlePassCommand);
		}
	}
	BoundCommandComponents.Reset();
}

void UWB_TeamCoordinatorComponent::HandleLightTimer()
{
	UpdateFieldPlayers(EWB_AIEvalTrigger::LightTimer);
}

void UWB_TeamCoordinatorComponent::HandleSlowTimer()
{
	UpdateFieldPlayers(EWB_AIEvalTrigger::SlowTimer);
}

void UWB_TeamCoordinatorComponent::HandleCharacterZoneChanged(ACharacter* Character, EWB_FieldZone NewZone, EWB_FieldZone PreviousZone, int32 ZoneTeamIndex)
{
	if (!Character)
	{
		return;
	}
	// Zone seen by this team: the box of the team is Allied, the other one Enemy. The neutral space keeps the previous zone (mode kept).
	if (ZoneTeamIndex >= 0)
	{
		KnownZones.Add(Character, ZoneTeamIndex == TeamIndex ? EWB_FieldZone::Allied : EWB_FieldZone::Enemy);
	}
	else if (!KnownZones.Contains(Character))
	{
		KnownZones.Add(Character, EWB_FieldZone::Neutral);
	}
	UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
}

void UWB_TeamCoordinatorComponent::HandlePassCommand(APawn* Receiver, FVector BallVelocity)
{
	if (!Receiver || UWB_TeamLibrary::GetTeamOf(Receiver) != TeamIndex)
	{
		return;
	}
	PassReceiver = Receiver;
	PassTime = GetWorld()->GetTimeSeconds();
	bOffenseReassignPending = true;
	LogDecision(Receiver, TEXT("Pass receiver: goes to the reception point"));
	UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
}

void UWB_TeamCoordinatorComponent::OnFieldPossessionChanged(AActor* NewPossessor)
{
	if (!bFieldStarted)
	{
		return;
	}
	if (NewPossessor)
	{
		if (bKickoffActive)
		{
			bKickoffActive = false;
			LogDecision(KickoffTaker.Get(), TEXT("Kickoff over: a team took the ball"));
		}
		PassReceiver.Reset();
	}
	bOffenseReassignPending = true;
	UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
}

void UWB_TeamCoordinatorComponent::StartKickoff()
{
	if (!bFieldStarted || !AIProfile)
	{
		return;
	}
	bKickoffActive = true;
	KickoffStartTime = GetWorld()->GetTimeSeconds();
	// The taker is chosen by UpdateFieldPlayers, as soon as the ball is known (it may be respawning at the GO).
	KickoffTaker.Reset();
	KickoffChoice = EWB_KickoffChoice::None;
	NextBallSearchTime = 0.0;
	UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
}

void UWB_TeamCoordinatorComponent::NotifyKickoffDashDone(APawn* Taker)
{
	if (!bKickoffActive || !Taker || KickoffTaker.Get() != Taker || KickoffChoice != EWB_KickoffChoice::Dash)
	{
		return;
	}
	KickoffChoice = EWB_KickoffChoice::Sprint;
	LogDecision(Taker, TEXT("Kickoff Dash over: sprints to the ball"));
	UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
}

void UWB_TeamCoordinatorComponent::SetCarryingShield(APawn* Member, bool bCarrying)
{
	FWB_FieldMemberState* State = FindFieldState(Member);
	if (!State || State->bCarryingShield == bCarrying)
	{
		return;
	}
	State->bCarryingShield = bCarrying;
	LogDecision(Member, bCarrying ? TEXT("Carries a shield object to its goal") : TEXT("Shield transport over"));
	if (!bCarrying)
	{
		// The object may now be "in hands" (interrupted transport): written at once.
		UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
	}
}

void UWB_TeamCoordinatorComponent::NotifySentinelSearchFailed(APawn* Member)
{
	FWB_FieldMemberState* State = FindFieldState(Member);
	if (!State || !State->bSentinelWillBuild)
	{
		return;
	}
	State->bSentinelWillBuild = false;
	LogDecision(Member, TEXT("Sentinel: no shield object found, becomes Blocker"));
	UpdateFieldPlayers(EWB_AIEvalTrigger::Event);
}

void UWB_TeamCoordinatorComponent::NotifySearchFailed(APawn* Member)
{
	FWB_FieldMemberState* State = FindFieldState(Member);
	if (!State || !AIProfile)
	{
		return;
	}
	State->SearchBlockedUntil = GetWorld()->GetTimeSeconds() + AIProfile->FieldPlayer.SearchRetryDelay;
}

bool UWB_TeamCoordinatorComponent::IsSearchBlocked(const APawn* Member) const
{
	const FWB_FieldMemberState* State = FieldStates.FindByPredicate([Member](const FWB_FieldMemberState& Item) { return Item.Member == Member; });
	return State && GetWorld()->GetTimeSeconds() < State->SearchBlockedUntil;
}

// ---- Team ----

void UWB_TeamCoordinatorComponent::GatherFieldPlayers(TArray<APawn*>& OutMembers, TArray<APawn*>& OutOpponents) const
{
	const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this);
	auto IsField = [Roster](const APawn* Pawn) { return Pawn && !(Roster && Roster->IsGoalkeeper(Pawn)); };
	TArray<APawn*> All;
	GatherTeam(TeamIndex, All);
	OutMembers = All.FilterByPredicate(IsField);
	GatherTeam(1 - TeamIndex, All);
	OutOpponents = All.FilterByPredicate(IsField);
}

FWB_FieldMemberState* UWB_TeamCoordinatorComponent::FindFieldState(const APawn* Member)
{
	return FieldStates.FindByPredicate([Member](const FWB_FieldMemberState& State) { return State.Member == Member; });
}

bool UWB_TeamCoordinatorComponent::GetFieldMemberState(const APawn* Member, FWB_FieldMemberState& OutState) const
{
	const FWB_FieldMemberState* State = FieldStates.FindByPredicate([Member](const FWB_FieldMemberState& Entry) { return Entry.Member == Member; });
	if (!State)
	{
		return false;
	}
	OutState = *State;
	return true;
}

EWB_FieldZone UWB_TeamCoordinatorComponent::GetKnownZone(APawn* Character)
{
	if (!Character)
	{
		return EWB_FieldZone::Neutral;
	}
	if (const EWB_FieldZone* Known = KnownZones.Find(Character))
	{
		return *Known;
	}
	// First time: measured once (start of the field AI); afterwards only the zone events change it.
	const AWB_FieldLayout* Layout = AWB_FieldLayout::GetFieldLayout(this);
	const EWB_FieldZone Zone = Layout ? Layout->GetZoneAt(Character->GetActorLocation(), TeamIndex) : EWB_FieldZone::Neutral;
	KnownZones.Add(Character, Zone);
	return Zone;
}

EWB_FieldBand UWB_TeamCoordinatorComponent::UpdateKnownBand(APawn* Character)
{
	const AWB_FieldLayout* Layout = AWB_FieldLayout::GetFieldLayout(this);
	if (!Character || !Layout)
	{
		return EWB_FieldBand::None;
	}
	const EWB_FieldBand* Previous = KnownBands.Find(Character);
	const EWB_FieldBand Band = Layout->GetBandAt(Character->GetActorLocation(), Previous ? *Previous : EWB_FieldBand::None);
	KnownBands.Add(Character, Band);
	return Band;
}

// ---- Tokens and wall memory ----

int32 UWB_TeamCoordinatorComponent::GetDestructionTokensMax() const
{
	int32 Forced = 0;
	const UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	if (Debug && Debug->QueryGate(WBAITags::CoordTokens(), nullptr, nullptr, &Forced) == EWB_AIGateMode::Forced)
	{
		return FMath::Max(0, Forced);
	}
	return AIProfile ? AIProfile->FieldPlayer.DestructionTokensPerTeam : 0;
}

bool UWB_TeamCoordinatorComponent::RequestDestructionToken(APawn* Member)
{
	TokenHolders.RemoveAll([](const TWeakObjectPtr<APawn>& Holder) { return !Holder.IsValid(); });
	if (!Member)
	{
		return false;
	}
	if (TokenHolders.Contains(Member))
	{
		return true;
	}
	if (TokenHolders.Num() >= GetDestructionTokensMax())
	{
		LogDecision(Member, FString::Printf(TEXT("Destruction token refused (%d / %d in use)"), TokenHolders.Num(), GetDestructionTokensMax()));
		return false;
	}
	TokenHolders.Add(Member);
	LogDecision(Member, FString::Printf(TEXT("Destruction token taken (%d / %d)"), TokenHolders.Num(), GetDestructionTokensMax()));
	return true;
}

void UWB_TeamCoordinatorComponent::ReleaseDestructionToken(APawn* Member)
{
	if (Member && TokenHolders.Remove(Member) > 0)
	{
		LogDecision(Member, TEXT("Destruction token given back"));
	}
}

TArray<APawn*> UWB_TeamCoordinatorComponent::GetTokenHolders() const
{
	TArray<APawn*> Result;
	for (const TWeakObjectPtr<APawn>& Holder : TokenHolders)
	{
		if (APawn* Pawn = Holder.Get())
		{
			Result.Add(Pawn);
		}
	}
	return Result;
}

void UWB_TeamCoordinatorComponent::ReportWallDash(APawn* Member, AActor* Wall)
{
	if (!Wall || !AIProfile)
	{
		return;
	}
	const UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	// AI.Coord.WallMemory Off: the memory is frozen.
	if (Debug && Debug->QueryGate(WBAITags::CoordWallMemory(), nullptr) == EWB_AIGateMode::Off)
	{
		return;
	}
	int32& Count = WallDashCounts.FindOrAdd(Wall);
	++Count;
	if (Count > AIProfile->FieldPlayer.WallMaxDashesBeforeUnbreakable && !UnbreakableWalls.Contains(Wall))
	{
		UnbreakableWalls.Add(Wall);
		LogDecision(Member, FString::Printf(TEXT("Wall %s resists %d Dashes: remembered as unbreakable by the team"), *Wall->GetName(), Count));
	}
}

void UWB_TeamCoordinatorComponent::MarkWallUnbreakable(APawn* Member, AActor* Wall, const FString& Reason)
{
	if (Wall && !UnbreakableWalls.Contains(Wall))
	{
		UnbreakableWalls.Add(Wall);
		LogDecision(Member, FString::Printf(TEXT("Wall %s remembered as unbreakable by the team (%s)"), *Wall->GetName(), *Reason));
	}
}

bool UWB_TeamCoordinatorComponent::IsWallKnownUnbreakable(const AActor* Wall) const
{
	const UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	// AI.Coord.WallMemory Forced: the memory is emptied.
	if (Debug && Debug->QueryGate(WBAITags::CoordWallMemory(), nullptr) == EWB_AIGateMode::Forced)
	{
		return false;
	}
	return Wall && UnbreakableWalls.Contains(MakeWeakObjectPtr(const_cast<AActor*>(Wall)));
}

TArray<AActor*> UWB_TeamCoordinatorComponent::GetUnbreakableWalls() const
{
	TArray<AActor*> Result;
	for (const TWeakObjectPtr<AActor>& Wall : UnbreakableWalls)
	{
		if (AActor* Actor = Wall.Get())
		{
			Result.Add(Actor);
		}
	}
	return Result;
}

void UWB_TeamCoordinatorComponent::LogDecision(APawn* Member, const FString& Text) const
{
	UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	AController* Bot = Member ? Member->GetController() : nullptr;
	if (Debug && FieldBotOf(Member))
	{
		Debug->AddLogEntry(Bot, EWB_AILogKind::Role, Text);
	}
}

// ---- Decisions ----

void UWB_TeamCoordinatorComponent::AssignBands(const TArray<APawn*>& Members, bool bCheckDuplicates)
{
	const AWB_FieldLayout* Layout = AWB_FieldLayout::GetFieldLayout(this);
	if (!Layout)
	{
		return;
	}
	UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	const double Now = GetWorld()->GetTimeSeconds();
	const TArray<EWB_FieldBand> AllBands = { EWB_FieldBand::Upper, EWB_FieldBand::Center, EWB_FieldBand::Lower };

	TSet<EWB_FieldBand> Taken;
	TArray<FWB_FieldMemberState*> AutoBots;
	// Humans impose their band; locked bots (Forced, Off, paused) keep theirs.
	for (FWB_FieldMemberState& State : FieldStates)
	{
		if (!State.bIsBot)
		{
			if (State.AssignedBand != State.CurrentBand && State.CurrentBand != EWB_FieldBand::None)
			{
				State.AssignedBand = State.CurrentBand;
				State.BandSince = Now;
			}
			Taken.Add(State.AssignedBand);
			continue;
		}
		AController* Bot = State.Member ? State.Member->GetController() : nullptr;
		int32 ForcedBand = 0;
		const EWB_AIGateMode Mode = Debug ? Debug->QueryGate(WBAITags::CoordBand(), Bot, nullptr, &ForcedBand) : EWB_AIGateMode::Auto;
		if (Mode == EWB_AIGateMode::Forced && ForcedBand >= 1 && ForcedBand <= 3)
		{
			const EWB_FieldBand Band = static_cast<EWB_FieldBand>(ForcedBand);
			if (State.AssignedBand != Band)
			{
				State.AssignedBand = Band;
				State.BandSince = Now;
				LogDecision(State.Member, FString::Printf(TEXT("Band %s (forced by the debug)"), BandText(Band)));
			}
			Taken.Add(Band);
		}
		else if (Mode == EWB_AIGateMode::Off || (Debug && Debug->IsBotPaused(Bot)))
		{
			Taken.Add(State.AssignedBand);
		}
		else
		{
			AutoBots.Add(&State);
		}
	}

	// Auto bots keep their band when it is still free (oldest first); the others wait for a free band.
	AutoBots.Sort([](const FWB_FieldMemberState& A, const FWB_FieldMemberState& B) { return A.BandSince < B.BandSince; });
	TArray<FWB_FieldMemberState*> Waiting;
	for (FWB_FieldMemberState* State : AutoBots)
	{
		if (State->AssignedBand != EWB_FieldBand::None && !Taken.Contains(State->AssignedBand))
		{
			Taken.Add(State->AssignedBand);
		}
		else
		{
			Waiting.Add(State);
		}
	}
	// Free bands to the nearest waiting bot (the band a human left goes to the nearest bot).
	auto CostTo = [Layout, bCheckDuplicates](const APawn* Pawn, EWB_FieldBand Band)
	{
		const FVector Spot = Layout->GetBandCenterPoint(Band, Pawn->GetActorLocation());
		float Length = 0.f;
		if (bCheckDuplicates && UWB_FieldAIMeasureLibrary::GetNavPathLength(Pawn, Spot, Length))
		{
			return Length;
		}
		return static_cast<float>(FVector::Dist2D(Pawn->GetActorLocation(), Spot));
	};
	for (EWB_FieldBand Band : AllBands)
	{
		if (Taken.Contains(Band) || Waiting.IsEmpty())
		{
			continue;
		}
		int32 BestIndex = 0;
		float BestCost = TNumericLimits<float>::Max();
		for (int32 Index = 0; Index < Waiting.Num(); ++Index)
		{
			const float Cost = CostTo(Waiting[Index]->Member, Band);
			if (Cost < BestCost)
			{
				BestCost = Cost;
				BestIndex = Index;
			}
		}
		FWB_FieldMemberState* State = Waiting[BestIndex];
		LogDecision(State->Member, FString::Printf(TEXT("Band %s -> %s (nearest to the free band)"), BandText(State->AssignedBand), BandText(Band)));
		State->AssignedBand = Band;
		State->BandSince = Now;
		Taken.Add(Band);
		Waiting.RemoveAt(BestIndex);
	}

	// Duplicates (~every BandDuplicateCheckInterval): two auto bots standing in the same band swap their target bands when the NavMesh paths are shorter.
	if (!bCheckDuplicates)
	{
		return;
	}
	for (int32 A = 0; A < AutoBots.Num(); ++A)
	{
		for (int32 B = A + 1; B < AutoBots.Num(); ++B)
		{
			FWB_FieldMemberState* First = AutoBots[A];
			FWB_FieldMemberState* Second = AutoBots[B];
			if (First->CurrentBand != Second->CurrentBand || First->AssignedBand == Second->AssignedBand
				|| First->AssignedBand == EWB_FieldBand::None || Second->AssignedBand == EWB_FieldBand::None)
			{
				continue;
			}
			const float Current = CostTo(First->Member, First->AssignedBand) + CostTo(Second->Member, Second->AssignedBand);
			const float Swapped = CostTo(First->Member, Second->AssignedBand) + CostTo(Second->Member, First->AssignedBand);
			if (Swapped < Current)
			{
				Swap(First->AssignedBand, Second->AssignedBand);
				First->BandSince = Now;
				Second->BandSince = Now;
				LogDecision(First->Member, FString::Printf(TEXT("Band %s (two bots in one band: shortest NavMesh path)"), BandText(First->AssignedBand)));
				LogDecision(Second->Member, FString::Printf(TEXT("Band %s (two bots in one band: shortest NavMesh path)"), BandText(Second->AssignedBand)));
			}
		}
	}
}

void UWB_TeamCoordinatorComponent::AssignTargets(const TArray<APawn*>& Opponents)
{
	UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	const UWB_TeamCoordinatorComponent* OpponentCoordinator = GetTeamCoordinator(this, 1 - TeamIndex);
	for (FWB_FieldMemberState& State : FieldStates)
	{
		if (!State.Member)
		{
			continue;
		}
		AController* Bot = State.Member->GetController();
		int32 ForcedTarget = 0;
		const EWB_AIGateMode TargetMode = Debug ? Debug->QueryGate(WBAITags::CoordTarget(), Bot, nullptr, &ForcedTarget) : EWB_AIGateMode::Auto;
		if (TargetMode == EWB_AIGateMode::Off)
		{
			continue;
		}
		// Forced: the Nth field player of the other team (1 first, order of GatherFieldPlayers).
		if (TargetMode == EWB_AIGateMode::Forced)
		{
			APawn* Forced = Opponents.IsValidIndex(ForcedTarget - 1) ? Opponents[ForcedTarget - 1] : nullptr;
			if (Forced != State.ChaseTarget)
			{
				LogDecision(State.Member, Forced ? FString::Printf(TEXT("Target %s (forced by the debug)"), *Forced->GetName()) : FString(TEXT("No target (forced number out of range)")));
				State.ChaseTarget = Forced;
			}
			continue;
		}
		// The enemy of its band, nearest first. The band of an enemy is the one its coordinator gives it (a human: the band it stands in);
		// without that coordinator, the band it stands in.
		APawn* Best = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (APawn* Opponent : Opponents)
		{
			EWB_FieldBand OpponentBand = EWB_FieldBand::None;
			FWB_FieldMemberState OpponentState;
			if (OpponentCoordinator && OpponentCoordinator->GetFieldMemberState(Opponent, OpponentState) && OpponentState.AssignedBand != EWB_FieldBand::None)
			{
				OpponentBand = OpponentState.AssignedBand;
			}
			else if (const EWB_FieldBand* Known = KnownBands.Find(Opponent))
			{
				OpponentBand = *Known;
			}
			if (OpponentBand == EWB_FieldBand::None || OpponentBand != State.AssignedBand)
			{
				continue;
			}
			const double Distance = FVector::Dist2D(Opponent->GetActorLocation(), State.Member->GetActorLocation());
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = Opponent;
			}
		}
		if (Best != State.ChaseTarget)
		{
			LogDecision(State.Member, Best ? FString::Printf(TEXT("Target %s (enemy of its band %s)"), *Best->GetName(), BandText(State.AssignedBand))
				: FString::Printf(TEXT("No target (no enemy in band %s)"), BandText(State.AssignedBand)));
			State.ChaseTarget = Best;
		}
	}
}

void UWB_TeamCoordinatorComponent::AssignTasks(const TArray<APawn*>& Members, APawn* Carrier, bool bTeamHasBall, bool bReassignOffense)
{
	UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	const FWB_FieldPlayerAISettings& Settings = AIProfile->FieldPlayer;
	const double Now = GetWorld()->GetTimeSeconds();

	auto ForcedTask = [Debug](const APawn* Member, int32& OutTask)
	{
		OutTask = 0;
		return Debug ? Debug->QueryGate(WBAITags::CoordTask(), Member ? Member->GetController() : nullptr, nullptr, &OutTask) : EWB_AIGateMode::Auto;
	};

	// ---- Offensive: at the possession and at each pass (never continuously), the hold time apart ----
	const UWB_TeamGoalComponent* EnemyGoal = UWB_TeamGoalComponent::FindGoalToAttack(this, TeamIndex, FVector::ZeroVector);
	TArray<FWB_FieldMemberState*> OffenseBots;
	for (FWB_FieldMemberState& State : FieldStates)
	{
		if (!State.bIsBot)
		{
			continue;
		}
		if (!bTeamHasBall || State.Member == Carrier)
		{
			State.OffensiveTask = EWB_OffensiveTask::None;
			continue;
		}
		OffenseBots.Add(&State);
	}
	const bool bNeedsTasks = OffenseBots.ContainsByPredicate([](const FWB_FieldMemberState* State) { return State->OffensiveTask == EWB_OffensiveTask::None; });
	if (EnemyGoal && (bReassignOffense || bNeedsTasks))
	{
		// Scout: the bot nearest to the enemy territory (its goal). Support: the others.
		FWB_FieldMemberState* Scout = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (FWB_FieldMemberState* State : OffenseBots)
		{
			const double Distance = FVector::Dist2D(State->Member->GetActorLocation(), EnemyGoal->GetAimLocation());
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Scout = State;
			}
		}
		// One Scout only: the current Scout keeps the task during its hold time (the others become Support).
		for (FWB_FieldMemberState* State : OffenseBots)
		{
			if (State->OffensiveTask == EWB_OffensiveTask::Scout && Now - State->OffensiveTaskSince < Settings.OffensiveTaskMinHoldTime)
			{
				Scout = State;
				break;
			}
		}
		for (FWB_FieldMemberState* State : OffenseBots)
		{
			int32 Forced = 0;
			const EWB_AIGateMode Mode = ForcedTask(State->Member, Forced);
			EWB_OffensiveTask NewTask = State == Scout ? EWB_OffensiveTask::Scout : EWB_OffensiveTask::Support;
			if (Mode == EWB_AIGateMode::Off || (Debug && Debug->IsBotPaused(State->Member->GetController())))
			{
				continue;
			}
			if (Mode == EWB_AIGateMode::Forced && (Forced == 1 || Forced == 2))
			{
				NewTask = Forced == 1 ? EWB_OffensiveTask::Scout : EWB_OffensiveTask::Support;
			}
			else if (State->OffensiveTask != EWB_OffensiveTask::None && NewTask != EWB_OffensiveTask::Scout && Now - State->OffensiveTaskSince < Settings.OffensiveTaskMinHoldTime)
			{
				continue;
			}
			if (NewTask != State->OffensiveTask)
			{
				LogDecision(State->Member, FString::Printf(TEXT("%s -> %s (%s)"), TaskText(State->OffensiveTask), TaskText(NewTask),
					Mode == EWB_AIGateMode::Forced ? TEXT("forced by the debug") : (NewTask == EWB_OffensiveTask::Scout ? TEXT("nearest to the enemy territory") : TEXT("not the nearest to the enemy territory"))));
				State->OffensiveTask = NewTask;
				State->OffensiveTaskSince = Now;
				// A new Scout looks at the enemy goal again.
				State->bEnemyGoalSeen = false;
			}
		}
	}

	// ---- Defensive, allied zone: Sentinel = the bot nearest to its own goal, the others Blockers ----
	const UWB_TeamGoalComponent* OwnGoal = UWB_TeamGoalComponent::FindGoalDefendedBy(this, TeamIndex);
	TArray<APawn*> Candidates;
	for (FWB_FieldMemberState& State : FieldStates)
	{
		if (State.bIsBot && !bTeamHasBall && State.Zone == EWB_FieldZone::Allied)
		{
			Candidates.Add(State.Member);
		}
	}
	// Hysteresis of the team roles (RoleSwitchMargin of the profile): the Sentinel changes only for a clearly nearer bot.
	APawn* PreviousSentinel = nullptr;
	for (const FWB_FieldMemberState& State : FieldStates)
	{
		if (State.DefensiveTask == EWB_DefensiveTask::Sentinel)
		{
			PreviousSentinel = State.Member;
		}
	}
	const double SentinelSince = 0.0;
	APawn* Sentinel = nullptr;
	if (OwnGoal && !Candidates.IsEmpty())
	{
		const FVector GoalLocation = OwnGoal->GetAimLocation();
		Sentinel = PickWithHysteresis(Candidates, PreviousSentinel, SentinelSince, [&GoalLocation](const APawn* P) { return FVector::Dist2D(P->GetActorLocation(), GoalLocation); }, Now, false);
	}
	for (FWB_FieldMemberState& State : FieldStates)
	{
		if (!State.bIsBot)
		{
			continue;
		}
		int32 Forced = 0;
		const EWB_AIGateMode Mode = ForcedTask(State.Member, Forced);
		if (Mode == EWB_AIGateMode::Off || (Debug && Debug->IsBotPaused(State.Member->GetController())))
		{
			continue;
		}
		EWB_DefensiveTask NewTask = EWB_DefensiveTask::None;
		if (Candidates.Contains(State.Member))
		{
			NewTask = State.Member == Sentinel ? EWB_DefensiveTask::Sentinel : EWB_DefensiveTask::Blocker;
		}
		if (Mode == EWB_AIGateMode::Forced && (Forced == 3 || Forced == 4))
		{
			NewTask = Forced == 3 ? EWB_DefensiveTask::Sentinel : EWB_DefensiveTask::Blocker;
		}
		if (NewTask == State.DefensiveTask)
		{
			continue;
		}
		if (NewTask == EWB_DefensiveTask::Sentinel)
		{
			// SentinelWillBuild: drawn when the bot becomes Sentinel.
			const int32 Choice = Debug ? Debug->DrawWeighted(State.Member->GetController(), WBAITags::DrawSentinelWillBuild(), { TEXT("Build"), TEXT("Block") },
				{ Settings.SentinelBuildWeight, Settings.SentinelBlockWeight }) : 0;
			State.bSentinelWillBuild = Choice == 0;
		}
		if (NewTask != EWB_DefensiveTask::None || State.DefensiveTask != EWB_DefensiveTask::None)
		{
			LogDecision(State.Member, FString::Printf(TEXT("%s -> %s (%s)"), TaskText(State.DefensiveTask), TaskText(NewTask),
				Mode == EWB_AIGateMode::Forced ? TEXT("forced by the debug") : (NewTask == EWB_DefensiveTask::Sentinel ? TEXT("nearest to its goal") : TEXT("allied zone"))));
		}
		State.DefensiveTask = NewTask;
	}
}

// ---- Update ----

void UWB_TeamCoordinatorComponent::UpdateFieldPlayers(EWB_AIEvalTrigger Trigger)
{
	if (!AIProfile || !bFieldStarted)
	{
		return;
	}
	FieldBots.RemoveAll([](const TWeakObjectPtr<AWB_SoccerAIController_Base>& Bot) { return !Bot.IsValid() || !Bot->IsUsingFieldPlayerTree(); });
	if (FieldBots.IsEmpty())
	{
		return;
	}
	const FWB_FieldPlayerAISettings& Settings = AIProfile->FieldPlayer;
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bSlow = Trigger == EWB_AIEvalTrigger::SlowTimer;

	TArray<APawn*> Members;
	TArray<APawn*> Opponents;
	GatherFieldPlayers(Members, Opponents);
	AActor* Ball = GetBall();
	APawn* Carrier = Ball ? Cast<APawn>(UWB_BallPossessionSubsystem::GetBallPossessor(this, Ball)) : nullptr;
	const bool bTeamHasBall = Carrier && Members.Contains(Carrier);

	// Kickoff safety time, pass in flight time.
	if (bKickoffActive && Now - KickoffStartTime > Settings.KickoffMaxDuration)
	{
		bKickoffActive = false;
	}
	// Kickoff taker: the field bot in front of the ball (the nearest to it), with its KickoffChoice draw.
	if (bKickoffActive && !KickoffTaker.IsValid() && Ball)
	{
		TArray<APawn*> Bots = Members.FilterByPredicate([](const APawn* Member) { return FieldBotOf(Member) != nullptr; });
		float Distance = 0.f;
		if (APawn* Taker = UWB_FieldAIMeasureLibrary::FindNearestPawn(Ball->GetActorLocation(), Bots, Distance))
		{
			KickoffTaker = Taker;
			UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
			const int32 Choice = Debug ? Debug->DrawWeighted(Taker->GetController(), WBAITags::DrawKickoffChoice(), { TEXT("Walk"), TEXT("Sprint"), TEXT("Dash") },
				{ Settings.KickoffWalkWeight, Settings.KickoffSprintWeight, Settings.KickoffDashWeight }) : 0;
			KickoffChoice = static_cast<EWB_KickoffChoice>(Choice + 1);
			// A new kickoff picks a new Dash target (the key keeps the one of the last kickoff).
			if (AWB_SoccerAIController_Base* TakerBot = FieldBotOf(Taker))
			{
				if (UBlackboardComponent* TakerBlackboard = TakerBot->GetBlackboardComponent())
				{
					TakerBlackboard->ClearValue(WBFieldKeys::DashTarget);
				}
			}
			LogDecision(Taker, TEXT("Kickoff taker (in front of the ball)"));
		}
	}
	if (PassReceiver.IsValid() && Now - PassTime > AIProfile->ReceivePassMaxTime)
	{
		PassReceiver.Reset();
	}

	// Members: states kept from the last update, the pass commands bound once.
	TArray<FWB_FieldMemberState> NewStates;
	for (APawn* Member : Members)
	{
		FWB_FieldMemberState State;
		if (const FWB_FieldMemberState* Previous = FindFieldState(Member))
		{
			State = *Previous;
		}
		State.Member = Member;
		State.bIsBot = FieldBotOf(Member) != nullptr;
		State.CurrentBand = UpdateKnownBand(Member);
		const EWB_FieldZone Zone = GetKnownZone(Member);
		if (Zone != EWB_FieldZone::Neutral)
		{
			State.Zone = Zone;
		}
		NewStates.Add(State);
		if (UWB_PlayerCommandComponent* Commands = Member->FindComponentByClass<UWB_PlayerCommandComponent>())
		{
			if (!BoundCommandComponents.Contains(Commands))
			{
				Commands->OnPassCommand.AddUniqueDynamic(this, &UWB_TeamCoordinatorComponent::HandlePassCommand);
				BoundCommandComponents.Add(Commands);
			}
		}
	}
	FieldStates = MoveTemp(NewStates);
	for (APawn* Opponent : Opponents)
	{
		UpdateKnownBand(Opponent);
	}

	const bool bCheckDuplicates = Now >= NextBandDuplicateCheck;
	if (bCheckDuplicates)
	{
		NextBandDuplicateCheck = Now + Settings.BandDuplicateCheckInterval;
	}
	AssignBands(Members, bCheckDuplicates);
	AssignTargets(Opponents);
	AssignTasks(Members, Carrier, bTeamHasBall, bOffenseReassignPending);
	bOffenseReassignPending = false;

	UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	for (const TWeakObjectPtr<AWB_SoccerAIController_Base>& WeakBot : FieldBots)
	{
		AWB_SoccerAIController_Base* Bot = WeakBot.Get();
		const FWB_FieldMemberState* State = Bot ? FindFieldState(Bot->GetPawn()) : nullptr;
		if (!State || (Debug && Debug->IsBotPaused(Bot)))
		{
			continue;
		}
		if (Debug)
		{
			Debug->SetEvalTrigger(Bot, Trigger);
		}
		WriteBotKeys(Bot, *State, Members, Opponents, Ball, Carrier, Trigger, bSlow);
	}
}

void UWB_TeamCoordinatorComponent::WriteBotKeys(AWB_SoccerAIController_Base* Bot, const FWB_FieldMemberState& State, const TArray<APawn*>& Members,
	const TArray<APawn*>& Opponents, AActor* Ball, APawn* Carrier, EWB_AIEvalTrigger Trigger, bool bSlow)
{
	UBlackboardComponent* Blackboard = Bot->GetBlackboardComponent();
	APawn* Me = Bot->GetPawn();
	UWB_PlayerCommandComponent* Commands = Bot->GetCommands();
	UWB_PlayerStateComponent* PlayerState = Bot->GetPlayerStateComponent();
	if (!Blackboard || !Me || !Commands || !PlayerState)
	{
		return;
	}
	const FWB_FieldPlayerAISettings& Settings = AIProfile->FieldPlayer;
	UWB_AIDebugSubsystem* Debug = UWB_AIDebugSubsystem::GetAIDebug(this);
	const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(this);
	const FVector MyLocation = Me->GetActorLocation();
	const bool bTeamHasBall = Carrier && Members.Contains(Carrier);
	const bool bIsCarrier = Carrier == Me;
	const UWB_TeamGoalComponent* EnemyGoal = UWB_TeamGoalComponent::FindGoalToAttack(this, TeamIndex, MyLocation);
	const UWB_TeamGoalComponent* OwnGoal = UWB_TeamGoalComponent::FindGoalDefendedBy(this, TeamIndex);

	auto Measure = [&](const FGameplayTag& Tag, float Neutral, TFunctionRef<float()> Compute)
	{
		return Debug ? Debug->GatedMeasure(Bot, Tag, Neutral, Trigger, Compute) : Compute();
	};

	// ---- Situation ----
	Blackboard->SetValueAsBool(WBFieldKeys::TeamHasBall, bTeamHasBall);
	Blackboard->SetValueAsBool(WBFieldKeys::IsCarrier, bIsCarrier);
	Blackboard->SetValueAsObject(WBFieldKeys::Carrier, bTeamHasBall ? Carrier : nullptr);
	Blackboard->SetValueAsBool(WBFieldKeys::BallIsFree, Ball && !Carrier);
	if (Ball)
	{
		Blackboard->SetValueAsVector(WBFieldKeys::BallLocation, Ball->GetActorLocation());
	}
	else
	{
		Blackboard->ClearValue(WBFieldKeys::BallLocation);
	}

	// ---- Band, zone, tasks, target ----
	Blackboard->SetValueAsEnum(WBFieldKeys::MyBand, static_cast<uint8>(State.AssignedBand));
	Blackboard->SetValueAsBool(WBFieldKeys::InOwnBand, State.AssignedBand == EWB_FieldBand::None || State.CurrentBand == State.AssignedBand);
	Blackboard->SetValueAsEnum(WBFieldKeys::MyZone, static_cast<uint8>(State.Zone));
	Blackboard->SetValueAsEnum(WBFieldKeys::CarrierZone, static_cast<uint8>(Carrier ? GetKnownZone(Carrier) : EWB_FieldZone::Neutral));
	Blackboard->SetValueAsEnum(WBFieldKeys::OffensiveTask, static_cast<uint8>(State.OffensiveTask));
	Blackboard->SetValueAsEnum(WBFieldKeys::DefensiveTask, static_cast<uint8>(State.DefensiveTask));
	Blackboard->SetValueAsObject(WBFieldKeys::ChaseTarget, State.ChaseTarget);
	Blackboard->SetValueAsEnum(WBFieldKeys::TargetZone, static_cast<uint8>(State.ChaseTarget ? GetKnownZone(State.ChaseTarget) : EWB_FieldZone::Neutral));
	Blackboard->SetValueAsBool(WBFieldKeys::TargetHasBall, State.ChaseTarget && State.ChaseTarget == Carrier);
	Blackboard->SetValueAsFloat(WBFieldKeys::TargetDist, Measure(WBAITags::MeasureTargetDist(), 0.f, [&]()
	{
		return State.ChaseTarget ? static_cast<float>(FVector::Dist2D(State.ChaseTarget->GetActorLocation(), MyLocation)) : 0.f;
	}));
	Blackboard->SetValueAsBool(WBFieldKeys::SentinelWillBuild, State.bSentinelWillBuild);

	// ---- Energy, held object ----
	// Exhausted (no sprint, no Dash until 100 %): the energy counts as empty for the branches.
	Blackboard->SetValueAsFloat(WBFieldKeys::Energy, Commands->IsExhausted() ? 0.f : Commands->GetEnergyPercent());
	// A shield object carried by the Sentinel is not "in hands" for BT_Lancer (WB Place Shield carries it).
	if (!PlayerState->IsHoldingAnything() || Commands->IsHoldingBall() || State.bCarryingShield)
	{
		Blackboard->ClearValue(WBFieldKeys::HeldObject);
	}
	else if (!Blackboard->GetValueAsObject(WBFieldKeys::HeldObject))
	{
		Blackboard->SetValueAsObject(WBFieldKeys::HeldObject, UWB_FieldAIMeasureLibrary::GetHeldObject(Me));
	}

	// ---- Nearest enemy ----
	float NearestDistance = 0.f;
	APawn* Nearest = UWB_FieldAIMeasureLibrary::FindNearestPawn(MyLocation, Opponents, NearestDistance);
	Blackboard->SetValueAsObject(WBFieldKeys::NearestEnemy, Nearest);
	Blackboard->SetValueAsFloat(WBFieldKeys::NearestEnemyDist, Measure(WBAITags::MeasureNearestEnemyDist(), FarDistance, [&]() { return Nearest ? NearestDistance : FarDistance; }));

	// ---- Kickoff, free ball ----
	Blackboard->SetValueAsBool(WBFieldKeys::KickoffActive, bKickoffActive);
	Blackboard->SetValueAsBool(WBFieldKeys::IsKickoffTaker, bKickoffActive && KickoffTaker.Get() == Me);
	Blackboard->SetValueAsEnum(WBFieldKeys::KickoffChoice, static_cast<uint8>(KickoffTaker.Get() == Me ? KickoffChoice : EWB_KickoffChoice::None));
	if (bKickoffActive && KickoffTaker.Get() == Me && KickoffChoice == EWB_KickoffChoice::Dash)
	{
		// Kickoff Dash: on the opponent in front of the taker (the nearest one), locked once chosen. A new value of the key would restart the branch
		// (Blackboard condition) and cut the walk around the ball.
		const UObject* Locked = Blackboard->GetValueAsObject(WBFieldKeys::DashTarget);
		if (!Locked || !Opponents.Contains(Cast<APawn>(Locked)))
		{
			Blackboard->SetValueAsObject(WBFieldKeys::DashTarget, Nearest);
		}
	}
	bool bNearestToBall = false;
	if (Ball && !Carrier)
	{
		// In each team, the bot nearest to the ball goes for it.
		TArray<APawn*> TeamBots = Members.FilterByPredicate([](const APawn* Member) { return FieldBotOf(Member) != nullptr; });
		float Distance = 0.f;
		bNearestToBall = UWB_FieldAIMeasureLibrary::FindNearestPawn(Ball->GetActorLocation(), TeamBots, Distance) == Me;
	}
	Blackboard->SetValueAsBool(WBFieldKeys::IsNearestToBall, bNearestToBall);

	// ---- Goalkeeper carrier ----
	const bool bGoalkeeperCarrier = Carrier && Roster && Roster->IsGoalkeeper(Carrier);
	const bool bGKAlly = bGoalkeeperCarrier && UWB_TeamLibrary::GetTeamOf(Carrier) == TeamIndex;
	Blackboard->SetValueAsObject(WBFieldKeys::GoalkeeperCarrier, bGoalkeeperCarrier ? Carrier : nullptr);
	Blackboard->SetValueAsBool(WBFieldKeys::GKCarrierIsAlly, bGKAlly);
	bool bPresser = false;
	if (bGoalkeeperCarrier && !bGKAlly && EnemyGoal)
	{
		// The bot nearest to the net of the enemy goalkeeper presses the reception.
		TArray<APawn*> TeamBots = Members.FilterByPredicate([](const APawn* Member) { return FieldBotOf(Member) != nullptr; });
		float Distance = 0.f;
		bPresser = UWB_FieldAIMeasureLibrary::FindNearestPawn(EnemyGoal->GetAimLocation(), TeamBots, Distance) == Me;
	}
	Blackboard->SetValueAsBool(WBFieldKeys::IsPresser, bPresser);
	bool bGoalkeeperBuilding = false;
	if (const APawn* Goalkeeper = Roster ? Roster->GetGoalkeeperOfTeam(TeamIndex) : nullptr)
	{
		const AWB_SoccerAIController_Base* GoalkeeperBot = Cast<AWB_SoccerAIController_Base>(Goalkeeper->GetController());
		bGoalkeeperBuilding = GoalkeeperBot && GoalkeeperBot->IsBuildingShield();
	}
	Blackboard->SetValueAsBool(WBFieldKeys::GoalkeeperBuilding, bGoalkeeperBuilding);

	// ---- Pass reception ----
	const bool bReceiver = PassReceiver.Get() == Me;
	Blackboard->SetValueAsBool(WBFieldKeys::IsPassReceiver, bReceiver);
	if (bReceiver && Ball)
	{
		Blackboard->SetValueAsVector(WBFieldKeys::PassReceivePoint, Bot->ComputePassReceivePoint(Ball));
		const UWB_PassProfile* PassProfile = Commands->PassProfile.Get();
		Blackboard->SetValueAsEnum(WBFieldKeys::PassMode, static_cast<uint8>(PassProfile ? PassProfile->PassAimMode : EWB_PassAimMode::Lead));
	}

	// ---- Distances to the goals ----
	const float GoalDist = Measure(WBAITags::MeasureGoalDist(), FarDistance, [&]()
	{
		return EnemyGoal ? static_cast<float>(FVector::Dist2D(EnemyGoal->GetAimLocation(), MyLocation)) : FarDistance;
	});
	Blackboard->SetValueAsFloat(WBFieldKeys::GoalDist, GoalDist);
	const bool bEnemyCarrier = Carrier && !bTeamHasBall;
	Blackboard->SetValueAsFloat(WBFieldKeys::CarrierToOwnGoalDist, Measure(WBAITags::MeasureCarrierToOwnGoalDist(), FarDistance, [&]()
	{
		return (bEnemyCarrier && OwnGoal) ? static_cast<float>(FVector::Dist2D(OwnGoal->GetAimLocation(), Carrier->GetActorLocation())) : FarDistance;
	}));

	// ---- Carrier of the team: pressure, available ally (light timer) ----
	bool bFromBehind = false;
	const float Pressure = Measure(WBAITags::MeasureCarrierPressure(), 0.f, [&]()
	{
		if (!bTeamHasBall)
		{
			return 0.f;
		}
		const FVector Forward = EnemyGoal ? EnemyGoal->GetAimLocation() - Carrier->GetActorLocation() : Carrier->GetActorForwardVector();
		APawn* Presser = nullptr;
		return UWB_FieldAIMeasureLibrary::MeasureCarrierPressure(Carrier, Opponents, Forward, Settings.CarrierPressureFrontDistance,
			Settings.CarrierPressureBackDistance, bFromBehind, Presser) ? 1.f : 0.f;
	});
	Blackboard->SetValueAsBool(WBFieldKeys::CarrierUnderPressure, Pressure > 0.5f);
	Blackboard->SetValueAsBool(WBFieldKeys::PressureFromBehind, Pressure > 0.5f && bFromBehind);

	APawn* PassTarget = nullptr;
	Measure(WBAITags::MeasurePassTarget(), 0.f, [&]()
	{
		if (bIsCarrier)
		{
			PassTarget = UWB_FieldAIMeasureLibrary::FindAvailablePassTarget(Me, Members, Opponents, Settings.PassAllyEnemyClearance, Settings.PassLineBlockMinSizeRank,
				EnemyGoal ? EnemyGoal->GetAimLocation() : MyLocation);
		}
		return PassTarget ? 1.f : 0.f;
	});
	if (Debug && bIsCarrier && Debug->WantsGeometry(EWB_AIDebugLayer::PassLine, Bot))
	{
		TArray<FWB_AIRay> PassRays;
		if (PassTarget)
		{
			FWB_AIRay& Ray = PassRays.AddDefaulted_GetRef();
			Ray.Start = MyLocation;
			Ray.End = PassTarget->GetActorLocation();
		}
		Debug->RecordGeometry(Bot, EWB_AIDebugLayer::PassLine, PassRays);
	}
	Blackboard->SetValueAsObject(WBFieldKeys::PassTarget, PassTarget);

	// ---- Scout: enemy goal seen (close enough, line of sight) ----
	FWB_FieldMemberState* MutableState = FindFieldState(Me);
	const float GoalSeen = Measure(WBAITags::MeasureEnemyGoalSeen(), 0.f, [&]()
	{
		if (!MutableState || State.OffensiveTask != EWB_OffensiveTask::Scout || !EnemyGoal)
		{
			return 0.f;
		}
		if (!MutableState->bEnemyGoalSeen && FVector::Dist2D(MyLocation, EnemyGoal->GetAimLocation()) <= Settings.ScoutGoalCheckDistance)
		{
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(WBScoutGoalSight), false, Me);
			const FVector Eyes = MyLocation + FVector(0.f, 0.f, Me->BaseEyeHeight);
			MutableState->bEnemyGoalSeen = !GetWorld()->LineTraceSingleByChannel(Hit, Eyes, EnemyGoal->GetAimLocation(), ECC_Visibility, Params)
				|| FVector::Dist(Hit.ImpactPoint, EnemyGoal->GetAimLocation()) <= EnemyGoal->MouthHalfWidth;
			if (MutableState->bEnemyGoalSeen)
			{
				LogDecision(Me, TEXT("Scout: has looked at the enemy goal"));
			}
		}
		return MutableState->bEnemyGoalSeen ? 1.f : 0.f;
	});
	Blackboard->SetValueAsBool(WBFieldKeys::EnemyGoalSeen, GoalSeen > 0.5f);

	// ---- P3: Medium object on the pass line carrier - bot, near the bot ----
	AActor* LineObject = nullptr;
	Measure(WBAITags::MeasurePassLineObject(), 0.f, [&]()
	{
		if (!bTeamHasBall || bIsCarrier || State.Zone != EWB_FieldZone::Enemy)
		{
			return 0.f;
		}
		TArray<AActor*> Ignore{ Me, Carrier };
		if (Ball)
		{
			Ignore.Add(Ball);
		}
		float ToMe = 0.f;
		// Medium objects only (design: a Medium object about 3 m away on the line).
		LineObject = UWB_FieldAIMeasureLibrary::FindPassLineObject(this, Carrier->GetActorLocation(), MyLocation, 2, 2, Ignore, ToMe);
		if (ToMe > Settings.PassLineObjectPickDistance)
		{
			LineObject = nullptr;
		}
		return LineObject ? 1.f : 0.f;
	});
	Blackboard->SetValueAsObject(WBFieldKeys::PassLineObject, LineObject);

	// ---- Sentinel: enemy that takes a Large / XLarge object near the own goal ----
	APawn* Thief = nullptr;
	Measure(WBAITags::MeasureShieldThief(), 0.f, [&]()
	{
		if (!OwnGoal)
		{
			return 0.f;
		}
		float BestDistance = Settings.ShieldThiefGoalDistance;
		for (APawn* Opponent : Opponents)
		{
			AActor* Held = UWB_FieldAIMeasureLibrary::GetHeldObject(Opponent);
			const float Distance = Opponent ? static_cast<float>(FVector::Dist2D(Opponent->GetActorLocation(), OwnGoal->GetAimLocation())) : FarDistance;
			if (Held && UWB_FieldAIMeasureLibrary::GetActorSizeRank(Held) >= 3 && Distance <= BestDistance)
			{
				Thief = Opponent;
				BestDistance = Distance;
			}
		}
		return Thief ? 1.f : 0.f;
	});
	Blackboard->SetValueAsObject(WBFieldKeys::ShieldThief, Thief);

	// ---- Shot lines and ShotChoice (carrier close to the enemy goal) ----
	if (bIsCarrier && EnemyGoal && GoalDist <= Settings.FinishApproachDistance)
	{
		const int32 PreviousLines = Blackboard->GetValueAsInt(WBFieldKeys::BlockedShotLines);
		TArray<FWB_AIRay> Lines;
		const int32 Blocked = FMath::RoundToInt(Measure(WBAITags::MeasureBlockedShotLines(), 0.f, [&]()
		{
			return static_cast<float>(UWB_FieldAIMeasureLibrary::CountBlockedShotLines(this, Ball ? Ball->GetActorLocation() : MyLocation, EnemyGoal,
				Settings.ShotLineCount, Settings.PassLineBlockMinSizeRank, Me, Lines));
		}));
		if (Debug)
		{
			Debug->RecordGeometry(Bot, EWB_AIDebugLayer::ShotLines, Lines);
		}
		Blackboard->SetValueAsInt(WBFieldKeys::BlockedShotLines, Blocked);
		const EWB_ShotChoice Previous = static_cast<EWB_ShotChoice>(Blackboard->GetValueAsEnum(WBFieldKeys::ShotChoice));
		// A shot being aimed or charged keeps its choice: a new draw would restart the branch (the bot turned and charged again without ever shooting).
		const UBehaviorTreeComponent* TreeComp = Cast<UBehaviorTreeComponent>(Bot->GetBrainComponent());
		const bool bShooting = TreeComp && Cast<UBTTask_WBShoot>(TreeComp->GetActiveNode()) != nullptr;
		if (!bShooting && (Previous == EWB_ShotChoice::None || Blocked != PreviousLines))
		{
			const float ShootChance = Settings.ShootChanceByBlockedLines.IsEmpty() ? 0.f
				: Settings.ShootChanceByBlockedLines[FMath::Clamp(Blocked, 0, Settings.ShootChanceByBlockedLines.Num() - 1)];
			const FString Other = PassTarget ? TEXT("Pass") : TEXT("Wait");
			const int32 Choice = Debug ? Debug->DrawWeighted(Bot, WBAITags::DrawShotChoice(), { TEXT("Shoot"), Other }, { ShootChance, 1.f - ShootChance }) : 0;
			Blackboard->SetValueAsEnum(WBFieldKeys::ShotChoice, static_cast<uint8>(Choice == 0 ? EWB_ShotChoice::Shoot : (PassTarget ? EWB_ShotChoice::Pass : EWB_ShotChoice::Wait)));
		}
	}
	else
	{
		Blackboard->SetValueAsEnum(WBFieldKeys::ShotChoice, static_cast<uint8>(EWB_ShotChoice::None));
	}

	if (!bSlow)
	{
		return;
	}

	// ---- Slow timer: goal ray grids, wall fan, path or wall ----
	TArray<FWB_AIRay> Rays;
	int32 Large = 0;
	int32 Medium = 0;
	Blackboard->SetValueAsFloat(WBFieldKeys::EnemyGoalCoverage, Measure(WBAITags::MeasureEnemyGoalCoverage(), 0.f, [&]()
	{
		return UWB_FieldAIMeasureLibrary::MeasureGoalCoverage(this, EnemyGoal, AIProfile->ShieldGridColumns, AIProfile->ShieldGridRows, AIProfile->ShieldTraceLength, nullptr, Rays, Large, Medium);
	}));
	const bool bGridGeometry = Debug && Debug->WantsGeometry(EWB_AIDebugLayer::GoalGrid, Bot);
	if (bGridGeometry)
	{
		Debug->RecordGeometry(Bot, EWB_AIDebugLayer::GoalGrid, Rays);
		Rays.Reset();
	}
	Blackboard->SetValueAsFloat(WBFieldKeys::OwnGoalCoverage, Measure(WBAITags::MeasureOwnGoalCoverage(), 0.f, [&]()
	{
		return UWB_FieldAIMeasureLibrary::MeasureGoalCoverage(this, OwnGoal, AIProfile->ShieldGridColumns, AIProfile->ShieldGridRows, AIProfile->ShieldTraceLength, nullptr, Rays, Large, Medium);
	}));
	if (bGridGeometry)
	{
		Debug->RecordGeometry(Bot, EWB_AIDebugLayer::GoalGrid, Rays, true);
	}
	Rays.Reset();

	const float WallRatio = Measure(WBAITags::MeasureWallAheadRatio(), 0.f, [&]()
	{
		if (!bIsCarrier || !EnemyGoal)
		{
			return 0.f;
		}
		return UWB_FieldAIMeasureLibrary::MeasureWallAheadRatio(this, MyLocation, EnemyGoal->GetAimLocation() - MyLocation, Settings.WallFanAngle, Settings.WallFanRange,
			Settings.WallFanRayCount, Me, Rays);
	});
	if (Debug)
	{
		Debug->RecordGeometry(Bot, EWB_AIDebugLayer::WallFan, Rays);
	}
	const float PreviousRatio = Blackboard->GetValueAsFloat(WBFieldKeys::WallAheadRatio);
	Blackboard->SetValueAsFloat(WBFieldKeys::WallAheadRatio, WallRatio);
	if (WallRatio < Settings.WallAheadThreshold)
	{
		Blackboard->SetValueAsBool(WBFieldKeys::KickWallChoice, false);
	}
	else if (PreviousRatio < Settings.WallAheadThreshold)
	{
		// The way just got blocked: KickWallChoice draw (go on / kick into the wall).
		const int32 Choice = Debug ? Debug->DrawWeighted(Bot, WBAITags::DrawKickWallChoice(), { TEXT("Go on"), TEXT("Kick into the wall") },
			{ Settings.CarrierAdvanceWeight, Settings.CarrierKickWallWeight }) : 0;
		Blackboard->SetValueAsBool(WBFieldKeys::KickWallChoice, Choice == 1);
	}

	// Path or wall: a chaser in the enemy zone compares the NavMesh path to its target with the way through a seen, damaged wall.
	AActor* Wall = nullptr;
	Measure(WBAITags::MeasurePathVsWall(), 0.f, [&]()
	{
		if (!State.ChaseTarget || State.Zone != EWB_FieldZone::Enemy || Commands->GetEnergyPercent() < Settings.WallShortcutMinEnergy)
		{
			return 0.f;
		}
		const UWB_PlayerDashProfile* DashProfile = Commands->GetDashProfile();
		const float ChargedDamage = DashProfile ? DashProfile->DashFullDamage : 0.f;
		float PathLength = 0.f;
		float WallWay = 0.f;
		TArray<FWB_AIRay> PathRays;
		const bool bPathGeometry = Debug && Debug->WantsGeometry(EWB_AIDebugLayer::PathVsWall, Bot);
		const bool bWorth = UWB_FieldAIMeasureLibrary::ComparePathWithWall(Me, State.ChaseTarget->GetActorLocation(), Settings.WallShortcutRatio, ChargedDamage,
			[this](const AActor* Candidate) { return IsWallKnownUnbreakable(Candidate); }, Wall, PathLength, WallWay, bPathGeometry ? &PathRays : nullptr);
		if (bPathGeometry)
		{
			Debug->RecordGeometry(Bot, EWB_AIDebugLayer::PathVsWall, PathRays);
		}
		if (!bWorth)
		{
			Wall = nullptr;
		}
		return bWorth ? 1.f : 0.f;
	});
	// Carrier facing a blocked way: the wall to kick into (the one hit by most rays of the fan).
	if (bIsCarrier && EnemyGoal && WallRatio >= Settings.WallAheadThreshold)
	{
		Wall = UWB_FieldAIMeasureLibrary::FindWallAhead(this, MyLocation, EnemyGoal->GetAimLocation() - MyLocation, Settings.WallFanAngle, Settings.WallFanRange,
			Settings.WallFanRayCount, Me);
	}
	Blackboard->SetValueAsObject(WBFieldKeys::WallToBreak, Wall);
}

#include "Hub/Launch/WB_LaunchFlowComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Hub/Launch/WB_LaunchRulesData.h"
#include "Hub/Launch/WB_MapInfo.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Hub/WB_HubGameState.h"
#include "Match/WB_TeamLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Session/WB_GameMode_Base.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionRulesData.h"
#include "Session/WB_SessionTags.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBLaunch, Log, All);

namespace WBLaunch
{
	constexpr int32 NumTeams = 2;

	/** Index wrapped in 0..Num-1. */
	static int32 WrapIndex(int32 Index, int32 Num)
	{
		return Num > 0 ? ((Index % Num) + Num) % Num : 0;
	}
}

UWB_LaunchFlowComponent::UWB_LaunchFlowComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UWB_LaunchFlowComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UWB_LaunchFlowComponent, State);
}

void UWB_LaunchFlowComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StepTimer);
		World->GetTimerManager().ClearTimer(CountdownTimer);
	}
	Super::EndPlay(EndPlayReason);
}

// ---- Reading ----

UWB_LaunchFlowComponent* UWB_LaunchFlowComponent::GetLaunchFlow(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AWB_HubGameState* HubState = World ? World->GetGameState<AWB_HubGameState>() : nullptr;
	return HubState ? HubState->GetLaunchFlow() : nullptr;
}

bool UWB_LaunchFlowComponent::FindLaunchPlayer(const AWB_PlayerState* PlayerState, FWB_LaunchPlayer& OutPlayer) const
{
	const FWB_LaunchPlayer* Found = PlayerState ? State.Players.FindByPredicate([PlayerState](const FWB_LaunchPlayer& Row) { return Row.PlayerState == PlayerState; }) : nullptr;
	OutPlayer = Found ? *Found : FWB_LaunchPlayer();
	return Found != nullptr;
}

double UWB_LaunchFlowComponent::GetServerTime() const
{
	const AGameStateBase* GameState = Cast<AGameStateBase>(GetOwner());
	return GameState ? GameState->GetServerWorldTimeSeconds() : 0.0;
}

float UWB_LaunchFlowComponent::GetStepTimeRemaining() const
{
	return IsLaunching() ? static_cast<float>(FMath::Max(0.0, State.StepEndTime - GetServerTime())) : 0.f;
}

float UWB_LaunchFlowComponent::GetCountdownRemaining() const
{
	return IsCountdownRunning() ? static_cast<float>(FMath::Max(0.0, State.CountdownEndTime - GetServerTime())) : 0.f;
}

int32 UWB_LaunchFlowComponent::GetTeamCount(int32 Team) const
{
	int32 Count = 0;
	for (const FWB_LaunchPlayer& Row : State.Players)
	{
		Count += Row.Team == Team ? 1 : 0;
	}
	return Count;
}

bool UWB_LaunchFlowComponent::IsTeamFull(int32 Team) const
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	return !Rules || GetTeamCount(Team) >= Rules->MaxPlayersPerTeam;
}

int32 UWB_LaunchFlowComponent::GetTeamSize() const
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	return Rules ? Rules->MaxPlayersPerTeam : 0;
}

bool UWB_LaunchFlowComponent::GetLaunchTeamDefinition(int32 Team, FWB_TeamDefinition& OutDefinition) const
{
	const UWB_TeamDefinitionData* TeamDefinitions = UWB_TeamLibrary::GetTeamDefinitions();
	if (!TeamDefinitions || !State.TeamColors.IsValidIndex(Team) || !TeamDefinitions->ChoosableTeams.IsValidIndex(State.TeamColors[Team]))
	{
		return false;
	}
	OutDefinition = TeamDefinitions->ChoosableTeams[State.TeamColors[Team]];
	return true;
}

bool UWB_LaunchFlowComponent::CanMoveTeam(const AWB_PlayerState* Player, int32 Direction) const
{
	const FWB_LaunchPlayer* Row = State.Players.FindByPredicate([Player](const FWB_LaunchPlayer& Entry) { return Entry.PlayerState == Player; });
	return Player && Row && State.Step == WBTags::Hub_Launch_Step_Teams && GetTeamAfterMove(*Row, Direction) != Row->Team;
}

int32 UWB_LaunchFlowComponent::GetTeamAfterMove(const FWB_LaunchPlayer& Row, int32 Direction) const
{
	if (Row.bReady || Direction == 0)
	{
		return Row.Team;
	}
	// Places from left to right: team 0, middle, team 1.
	const int32 Place = Row.Team == 0 ? 0 : (Row.Team == 1 ? 2 : 1);
	const int32 NewPlace = FMath::Clamp(Place + FMath::Sign(Direction), 0, 2);
	const int32 NewTeam = NewPlace == 0 ? 0 : (NewPlace == 2 ? 1 : -1);
	return NewTeam >= 0 && NewTeam != Row.Team && IsTeamFull(NewTeam) ? Row.Team : NewTeam;
}

int32 UWB_LaunchFlowComponent::GetMapVotes(const UWB_MapInfo* Map) const
{
	int32 Count = 0;
	for (const FWB_LaunchPlayer& Row : State.Players)
	{
		Count += (Map && Row.Map == Map) ? 1 : 0;
	}
	return Count;
}

FText UWB_LaunchFlowComponent::GetMapChancesText(FText FirstFormat, FText NextFormat) const
{
	TArray<const UWB_MapInfo*> Maps;
	for (const FWB_LaunchPlayer& Row : State.Players)
	{
		if (Row.Map)
		{
			Maps.AddUnique(Row.Map);
		}
	}
	Maps.StableSort([this](const UWB_MapInfo& A, const UWB_MapInfo& B) { return GetMapVotes(&A) > GetMapVotes(&B); });

	TArray<FText> Parts;
	for (const UWB_MapInfo* Map : Maps)
	{
		FFormatNamedArguments Arguments;
		Arguments.Add(TEXT("Map"), Map->DisplayName);
		Arguments.Add(TEXT("Votes"), GetMapVotes(Map));
		Arguments.Add(TEXT("Total"), State.Players.Num());
		Parts.Add(FText::Format(Parts.IsEmpty() ? FirstFormat : NextFormat, Arguments));
	}
	return FText::Join(FText::GetEmpty(), Parts);
}

// ---- Server: requests ----

bool UWB_LaunchFlowComponent::IsServer() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

FWB_LaunchPlayer* UWB_LaunchFlowComponent::FindInStep(const AWB_PlayerState* PlayerState, const FGameplayTag& Step)
{
	if (!IsServer() || !PlayerState || State.Step != Step)
	{
		return nullptr;
	}
	return State.Players.FindByPredicate([PlayerState](const FWB_LaunchPlayer& Row) { return Row.PlayerState == PlayerState; });
}

bool UWB_LaunchFlowComponent::ProposeMatch(AWB_PlayerState* Proposer)
{
	AWB_HubGameState* HubState = Cast<AWB_HubGameState>(GetOwner());
	if (!IsServer() || !HubState || !Proposer || IsLaunching() || HubState->GetHubPhase() != WBTags::Hub_Phase_Free)
	{
		UE_LOG(LogWBLaunch, Log, TEXT("Proposal of %s refused: the hub is not free."), *GetNameSafe(Proposer));
		return false;
	}
	const UWB_LaunchRulesData* Rules = UWB_LaunchRulesData::GetLaunchRules();
	const UWB_TeamDefinitionData* TeamDefinitions = UWB_TeamLibrary::GetTeamDefinitions();
	if (!Rules || !TeamDefinitions || !UWB_SessionRulesData::GetSessionRules())
	{
		return false;
	}
	const bool bMapsValid = !Rules->Maps.IsEmpty() && !Rules->Maps.ContainsByPredicate([](const TObjectPtr<UWB_MapInfo>& Map) { return !Map || Map->Level.IsNull(); });
	const int32 NumColors = TeamDefinitions->ChoosableTeams.Num();
	const bool bColorsValid = Rules->DefaultColorTeam0 != Rules->DefaultColorTeam1 && Rules->DefaultColorTeam0 < NumColors && Rules->DefaultColorTeam1 < NumColors;
	if (!bMapsValid || !bColorsValid)
	{
		UE_LOG(LogWBLaunch, Warning, TEXT("%s: Maps is empty or has an entry without Level, or the default team colors are not two different Choosable Teams. No match can be proposed."), *Rules->GetName());
		return false;
	}

	State = FWB_LaunchState();
	State.Proposer = Proposer;
	State.TeamColors = { Rules->DefaultColorTeam0, Rules->DefaultColorTeam1 };
	for (APlayerState* Player : HubState->PlayerArray)
	{
		AWB_PlayerState* WBPlayer = Cast<AWB_PlayerState>(Player);
		if (!WBPlayer || WBPlayer->IsABot() || WBPlayer->GetHubPresence() == WBTags::Hub_Presence_Leaving)
		{
			continue;
		}
		FWB_LaunchPlayer& Row = State.Players.AddDefaulted_GetRef();
		Row.PlayerState = WBPlayer;
		Row.Vote = WBPlayer == Proposer ? EWB_LaunchVote::Accepted : EWB_LaunchVote::Pending;
		Row.Map = Rules->Maps[0];
	}
	if (State.Players.IsEmpty())
	{
		State = FWB_LaunchState();
		return false;
	}

	HubState->SetJoinLocked(true);
	HubState->SetHubPhase(WBTags::Hub_Phase_Launching);
	for (const FWB_LaunchPlayer& Row : State.Players)
	{
		AWB_HubStation_Base::RemoveFromAllStations(this, Row.PlayerState);
	}
	UE_LOG(LogWBLaunch, Log, TEXT("%s proposes a match, %d player(s)."), *Proposer->GetPlayerName(), State.Players.Num());
	// A lone player: no vote, no teams, no draw (HM-28).
	EnterStep(State.Players.Num() == 1 ? WBTags::Hub_Launch_Step_Maps : WBTags::Hub_Launch_Step_Vote);
	return true;
}

void UWB_LaunchFlowComponent::SubmitVote(AWB_PlayerState* Player, bool bAccept)
{
	FWB_LaunchPlayer* Row = FindInStep(Player, WBTags::Hub_Launch_Step_Vote);
	if (!Row || Row->Vote != EWB_LaunchVote::Pending)
	{
		return;
	}
	Row->Vote = bAccept ? EWB_LaunchVote::Accepted : EWB_LaunchVote::Refused;
	if (!bAccept)
	{
		CancelLaunch(WBTags::Hub_Launch_Cancel_Refused, Player);
		return;
	}
	CheckAllDone();
	CommitState();
}

void UWB_LaunchFlowComponent::MoveTeam(AWB_PlayerState* Player, int32 Direction)
{
	FWB_LaunchPlayer* Row = FindInStep(Player, WBTags::Hub_Launch_Step_Teams);
	const int32 NewTeam = Row ? GetTeamAfterMove(*Row, Direction) : INDEX_NONE;
	if (!Row || NewTeam == Row->Team)
	{
		return;
	}
	Row->Team = NewTeam;
	CommitState();
}

void UWB_LaunchFlowComponent::CycleTeamColor(AWB_PlayerState* Player, int32 Direction)
{
	const FWB_LaunchPlayer* Row = FindInStep(Player, WBTags::Hub_Launch_Step_Teams);
	const UWB_TeamDefinitionData* TeamDefinitions = UWB_TeamLibrary::GetTeamDefinitions();
	if (!Row || !TeamDefinitions || !State.TeamColors.IsValidIndex(Row->Team) || Direction == 0)
	{
		return;
	}
	const int32 NumColors = TeamDefinitions->ChoosableTeams.Num();
	const int32 Step = FMath::Sign(Direction);
	int32 NewColor = WBLaunch::WrapIndex(State.TeamColors[Row->Team] + Step, NumColors);
	if (NewColor == State.TeamColors[WBLaunch::NumTeams - 1 - Row->Team])
	{
		NewColor = WBLaunch::WrapIndex(NewColor + Step, NumColors);
	}
	State.TeamColors[Row->Team] = NewColor;
	CommitState();
}

void UWB_LaunchFlowComponent::CycleMap(AWB_PlayerState* Player, int32 Direction)
{
	FWB_LaunchPlayer* Row = FindInStep(Player, WBTags::Hub_Launch_Step_Maps);
	const UWB_LaunchRulesData* Rules = UWB_LaunchRulesData::GetLaunchRules();
	if (!Row || !Rules || Rules->Maps.IsEmpty() || Row->bReady || Direction == 0)
	{
		return;
	}
	const int32 Current = Rules->Maps.IndexOfByKey(Row->Map);
	Row->Map = Rules->Maps[WBLaunch::WrapIndex(Current + FMath::Sign(Direction), Rules->Maps.Num())];
	CommitState();
}

void UWB_LaunchFlowComponent::SetReady(AWB_PlayerState* Player, bool bReady)
{
	const bool bTeams = State.Step == WBTags::Hub_Launch_Step_Teams;
	FWB_LaunchPlayer* Row = FindInStep(Player, bTeams ? WBTags::Hub_Launch_Step_Teams : WBTags::Hub_Launch_Step_Maps);
	if (!Row || Row->bReady == bReady || (bTeams && bReady && Row->Team < 0))
	{
		return;
	}
	if (!bReady && IsCountdownRunning())
	{
		if (!State.bCountdownCancellable)
		{
			return;
		}
		StopCountdown();
	}
	Row->bReady = bReady;
	CheckAllDone();
	CommitState();
}

void UWB_LaunchFlowComponent::CancelLaunch(FGameplayTag Reason, AWB_PlayerState* Player)
{
	if (!IsServer() || !IsLaunching())
	{
		return;
	}
	UE_LOG(LogWBLaunch, Log, TEXT("Launch cancelled: %s (%s)."), *Reason.ToString(), Player ? *Player->GetPlayerName() : TEXT("no player"));
	GetWorld()->GetTimerManager().ClearTimer(StepTimer);
	StopCountdown();
	MulticastCancelled(Reason, Player);
	State = FWB_LaunchState();
	if (AWB_HubGameState* HubState = Cast<AWB_HubGameState>(GetOwner()))
	{
		HubState->SetJoinLocked(false);
		HubState->SetHubPhase(WBTags::Hub_Phase_Free);
	}
	CommitState();
}

void UWB_LaunchFlowComponent::HandlePlayerLeft(AWB_PlayerState* Player)
{
	if (!IsServer() || !IsLaunching() || !Player)
	{
		return;
	}
	const int32 Index = State.Players.IndexOfByPredicate([Player](const FWB_LaunchPlayer& Row) { return Row.PlayerState == Player; });
	if (Index == INDEX_NONE)
	{
		return;
	}
	if (State.Step == WBTags::Hub_Launch_Step_Draw || State.Step == WBTags::Hub_Launch_Step_Travel)
	{
		// The draw is already on screen: its picture stays, so the winner keeps its place.
		State.Players[Index].PlayerState = nullptr;
		CommitState();
		return;
	}
	const bool bProposerOfVote = State.Step == WBTags::Hub_Launch_Step_Vote && State.Proposer == Player;
	State.Players.RemoveAt(Index);
	if (State.Proposer == Player)
	{
		State.Proposer = nullptr;
	}
	if (bProposerOfVote || State.Players.IsEmpty())
	{
		CancelLaunch(WBTags::Hub_Launch_Cancel_PlayerLeft, Player);
		return;
	}
	CheckAllDone();
	CommitState();
}

// ---- Server: steps ----

void UWB_LaunchFlowComponent::EnterStep(FGameplayTag NewStep)
{
	State.Step = NewStep;
	const UWB_LaunchRulesData* Rules = UWB_LaunchRulesData::GetLaunchRules();
	if (!Rules)
	{
		CancelLaunch(WBTags::Hub_Launch_Cancel_Failed);
		return;
	}
	float Duration = 0.f;
	if (NewStep == WBTags::Hub_Launch_Step_Vote)
	{
		Duration = Rules->VoteDuration;
	}
	else if (NewStep == WBTags::Hub_Launch_Step_Teams)
	{
		Duration = Rules->TeamDuration;
	}
	else if (NewStep == WBTags::Hub_Launch_Step_Maps)
	{
		Duration = Rules->MapDuration;
	}
	else if (NewStep == WBTags::Hub_Launch_Step_Draw)
	{
		Duration = Rules->DrawRollDuration + Rules->DrawResultDuration;
	}

	State.StepEndTime = GetServerTime() + Duration;
	for (FWB_LaunchPlayer& Row : State.Players)
	{
		Row.bReady = false;
	}
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(StepTimer);
	if (NewStep != WBTags::Hub_Launch_Step_Travel)
	{
		Timers.SetTimer(StepTimer, this, &UWB_LaunchFlowComponent::HandleStepTimeout, FMath::Max(Duration, KINDA_SMALL_NUMBER), false);
	}
	UE_LOG(LogWBLaunch, Log, TEXT("Launch step: %s (%.1f s)."), *NewStep.ToString(), Duration);
	CommitState();
}

void UWB_LaunchFlowComponent::HandleStepTimeout()
{
	if (State.Step == WBTags::Hub_Launch_Step_Draw)
	{
		StartCountdown(false);
		CommitState();
		return;
	}
	if (IsCountdownRunning())
	{
		// Everyone was ready just before the end: too late to change.
		State.bCountdownCancellable = false;
		CommitState();
		return;
	}
	if (State.Step == WBTags::Hub_Launch_Step_Vote)
	{
		const FWB_LaunchPlayer* Silent = State.Players.FindByPredicate([](const FWB_LaunchPlayer& Row) { return Row.Vote == EWB_LaunchVote::Pending; });
		CancelLaunch(WBTags::Hub_Launch_Cancel_NoAnswer, Silent ? Silent->PlayerState.Get() : nullptr);
		return;
	}
	if (State.Step == WBTags::Hub_Launch_Step_Teams)
	{
		PlaceUndecidedPlayers();
	}
	for (FWB_LaunchPlayer& Row : State.Players)
	{
		Row.bReady = true;
	}
	StartCountdown(false);
	CommitState();
}

void UWB_LaunchFlowComponent::CheckAllDone()
{
	const bool bVote = State.Step == WBTags::Hub_Launch_Step_Vote;
	for (const FWB_LaunchPlayer& Row : State.Players)
	{
		if (bVote ? Row.Vote != EWB_LaunchVote::Accepted : !Row.bReady)
		{
			return;
		}
	}
	if (!IsCountdownRunning())
	{
		StartCountdown(!bVote);
	}
}

void UWB_LaunchFlowComponent::StartCountdown(bool bCancellable)
{
	const UWB_LaunchRulesData* Rules = UWB_LaunchRulesData::GetLaunchRules();
	const float Duration = FMath::Max(Rules ? Rules->StepCountdown : 0.f, KINDA_SMALL_NUMBER);
	State.CountdownEndTime = GetServerTime() + Duration;
	State.bCountdownCancellable = bCancellable;
	GetWorld()->GetTimerManager().SetTimer(CountdownTimer, this, &UWB_LaunchFlowComponent::HandleCountdownOver, Duration, false);
}

void UWB_LaunchFlowComponent::StopCountdown()
{
	GetWorld()->GetTimerManager().ClearTimer(CountdownTimer);
	State.CountdownEndTime = 0.0;
	State.bCountdownCancellable = false;
}

void UWB_LaunchFlowComponent::HandleCountdownOver()
{
	StopCountdown();
	if (State.Step == WBTags::Hub_Launch_Step_Vote)
	{
		EnterStep(WBTags::Hub_Launch_Step_Teams);
	}
	else if (State.Step == WBTags::Hub_Launch_Step_Teams)
	{
		EnterStep(WBTags::Hub_Launch_Step_Maps);
	}
	else if (State.Step == WBTags::Hub_Launch_Step_Maps)
	{
		StartDraw();
	}
	else if (State.Step == WBTags::Hub_Launch_Step_Draw)
	{
		TravelToChosenMap();
	}
}

void UWB_LaunchFlowComponent::PlaceUndecidedPlayers()
{
	for (FWB_LaunchPlayer& Row : State.Players)
	{
		if (Row.Team >= 0)
		{
			continue;
		}
		const int32 Smallest = GetTeamCount(0) <= GetTeamCount(1) ? 0 : 1;
		if (IsTeamFull(Smallest))
		{
			UE_LOG(LogWBLaunch, Warning, TEXT("Both teams are full (MaxPlayersPerTeam of the session rules): %s gets no team."), *GetNameSafe(Row.PlayerState));
			continue;
		}
		Row.Team = Smallest;
	}
}

void UWB_LaunchFlowComponent::StartDraw()
{
	// One entry per player: a map chosen by three players has three chances.
	State.WinnerIndex = FMath::RandRange(0, State.Players.Num() - 1);
	State.ChosenMap = State.Players[State.WinnerIndex].Map;
	if (State.Players.Num() == 1)
	{
		TravelToChosenMap();
		return;
	}
	EnterStep(WBTags::Hub_Launch_Step_Draw);
}

void UWB_LaunchFlowComponent::TravelToChosenMap()
{
	AWB_GameMode_Base* GameMode = GetWorld()->GetAuthGameMode<AWB_GameMode_Base>();
	if (!GameMode || !State.ChosenMap)
	{
		CancelLaunch(WBTags::Hub_Launch_Cancel_Failed);
		return;
	}
	// A lone player skipped the Teams step: it goes to team 0.
	PlaceUndecidedPlayers();
	EnterStep(WBTags::Hub_Launch_Step_Travel);
	for (const FWB_LaunchPlayer& Row : State.Players)
	{
		if (Row.PlayerState)
		{
			Row.PlayerState->SetTeam(Row.Team);
		}
	}
	if (!GameMode->TravelToLaunchedMatch(State.ChosenMap->Level.GetLongPackageName(), State.TeamColors))
	{
		CancelLaunch(WBTags::Hub_Launch_Cancel_Failed);
	}
}

// ---- Notifications ----

void UWB_LaunchFlowComponent::CommitState()
{
	OnRep_State();
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
}

void UWB_LaunchFlowComponent::OnRep_State()
{
	if (NotifiedStep != State.Step)
	{
		NotifiedStep = State.Step;
		OnLaunchStepChanged.Broadcast(State.Step);
	}
	OnLaunchChanged.Broadcast();
}

void UWB_LaunchFlowComponent::MulticastCancelled_Implementation(FGameplayTag Reason, AWB_PlayerState* Player)
{
	OnLaunchCancelled.Broadcast(Reason, Player);
}

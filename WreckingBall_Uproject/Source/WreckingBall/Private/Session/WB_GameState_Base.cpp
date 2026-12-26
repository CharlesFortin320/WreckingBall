#include "Session/WB_GameState_Base.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Match/Flow/WB_MatchFlowSettings.h"
#include "Match/WB_TeamLibrary.h"
#include "NativeGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "Session/WB_PlayerState.h"
#include "TimerManager.h"
#include "UI/Kit/WB_UILibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBSessionState, Log, All);

/** Phase that draws the seed of the countdown (the tag itself lives in DefaultGameplayTags.ini). */
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_WB_MatchPhase_Countdown, "Match.Phase.Countdown");

/** Groups of the Motion Set drawn by the server (the tags themselves live in DefaultGameplayTags.ini). */
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_WB_Motion_Countdown, "UI.Motion.Countdown");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_WB_Motion_Out, "UI.Motion.Out");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_WB_Motion_Score, "UI.Motion.Score");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_WB_Motion_GoalTransition, "UI.Motion.GoalTransition");

namespace WB_GoalTransitionCues
{
	// Moments of a goal transition read by the match flow (names of FWB_MotionCue in the Motion Set).
	static const FName Covered(TEXT("Covered"));
	static const FName Uncovered(TEXT("Uncovered"));
}

void AWB_GameState_Base::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWB_GameState_Base, bJoinLocked);
	DOREPLIFETIME(AWB_GameState_Base, TeamColors);
	DOREPLIFETIME(AWB_GameState_Base, bAllPlayersLoaded);
	DOREPLIFETIME(AWB_GameState_Base, bLoadingOver);
	DOREPLIFETIME(AWB_GameState_Base, SessionTravelId);
	DOREPLIFETIME(AWB_GameState_Base, MatchPhase);
	DOREPLIFETIME(AWB_GameState_Base, MatchScores);
	DOREPLIFETIME(AWB_GameState_Base, MatchClock);
	DOREPLIFETIME(AWB_GameState_Base, CountdownStepsLeft);
	DOREPLIFETIME(AWB_GameState_Base, CountdownSeed);
	DOREPLIFETIME(AWB_GameState_Base, bKickedOff);
	DOREPLIFETIME(AWB_GameState_Base, FieldPlayers);
	DOREPLIFETIME(AWB_GameState_Base, BallCarrier);
	DOREPLIFETIME(AWB_GameState_Base, MotionPicks);
}

void AWB_GameState_Base::SetAllPlayersLoaded(bool bLoaded)
{
	if (bLoaded == bAllPlayersLoaded)
	{
		return;
	}
	bAllPlayersLoaded = bLoaded;
	OnRep_AllPlayersLoaded();
}

void AWB_GameState_Base::OnRep_AllPlayersLoaded()
{
	UE_LOG(LogWBSessionState, Log, TEXT("All players loaded: %s."), bAllPlayersLoaded ? TEXT("yes") : TEXT("waiting"));
	if (bAllPlayersLoaded)
	{
		OnAllPlayersLoaded.Broadcast();
	}
}

void AWB_GameState_Base::SetLoadingOver(bool bOver)
{
	if (!HasAuthority() || bOver == bLoadingOver)
	{
		return;
	}
	bLoadingOver = bOver;
	ForceNetUpdate();
	OnRep_LoadingOver();
}

void AWB_GameState_Base::OnRep_LoadingOver()
{
	UE_LOG(LogWBSessionState, Log, TEXT("Loading over: %s."), bLoadingOver ? TEXT("yes") : TEXT("no"));
	if (bLoadingOver)
	{
		OnLoadingOver.Broadcast();
	}
}

void AWB_GameState_Base::SetSessionTravelId(int32 TravelId)
{
	if (HasAuthority())
	{
		SessionTravelId = TravelId;
	}
}

void AWB_GameState_Base::SetJoinLocked(bool bLocked)
{
	if (bLocked == bJoinLocked)
	{
		return;
	}
	bJoinLocked = bLocked;
	OnRep_JoinLocked();
}

void AWB_GameState_Base::OnRep_JoinLocked()
{
	OnJoinLockChanged.Broadcast(bJoinLocked);
}

void AWB_GameState_Base::SetTeamColors(const TArray<int32>& NewColors)
{
	if (NewColors == TeamColors)
	{
		return;
	}
	if (!NewColors.IsEmpty())
	{
		const UWB_TeamDefinitionData* Definitions = UWB_TeamLibrary::GetTeamDefinitions();
		if (!Definitions)
		{
			return;
		}
		if (NewColors.Num() != 2 || NewColors[0] == NewColors[1] || !Definitions->ChoosableTeams.IsValidIndex(NewColors[0]) || !Definitions->ChoosableTeams.IsValidIndex(NewColors[1]))
		{
			UE_LOG(LogWBSessionState, Warning, TEXT("SetTeamColors refused: two different indices of Choosable Teams expected in %s."), *Definitions->GetName());
			return;
		}
	}
	TeamColors = NewColors;
	OnRep_TeamColors();
}

void AWB_GameState_Base::OnRep_TeamColors()
{
	OnTeamColorsChanged.Broadcast();
}

int32 AWB_GameState_Base::GetHumanCount() const
{
	int32 Count = 0;
	for (const APlayerState* PlayerState : PlayerArray)
	{
		Count += PlayerState && !PlayerState->IsABot() && !PlayerState->IsInactive() ? 1 : 0;
	}
	return Count;
}

float AWB_GameState_Base::GetMatchTimeRemaining() const
{
	const double Seconds = MatchClock.bRunning ? MatchClock.EndServerTime - GetServerWorldTimeSeconds() : MatchClock.SecondsLeft;
	return static_cast<float>(FMath::Max(Seconds, 0.0));
}

void AWB_GameState_Base::SetMatchPhase(FGameplayTag NewPhase)
{
	if (!HasAuthority() || NewPhase == MatchPhase)
	{
		return;
	}
	MatchPhase = NewPhase;
	if (MatchPhase == TAG_WB_MatchPhase_Countdown)
	{
		// One version for all the numbers of this countdown.
		CountdownSeed = FMath::Rand();
		DrawMotionVariant(TAG_WB_Motion_Countdown, CountdownSeed);
	}
	OnRep_MatchPhase();
	ForceNetUpdate();
}

void AWB_GameState_Base::OnRep_MatchPhase()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

void AWB_GameState_Base::SetMatchClock(float SecondsLeft, bool bRunning)
{
	if (!HasAuthority())
	{
		return;
	}
	MatchClock.bRunning = bRunning;
	MatchClock.SecondsLeft = FMath::Max(SecondsLeft, 0.f);
	MatchClock.EndServerTime = GetServerWorldTimeSeconds() + MatchClock.SecondsLeft;
	ForceNetUpdate();
}

void AWB_GameState_Base::NotifyCountdownStep(int32 StepsLeft)
{
	if (!HasAuthority())
	{
		return;
	}
	const int32 Index = GetMotionPickIndex(TAG_WB_Motion_Countdown);
	MulticastCountdownStep(StepsLeft, CountdownSeed, Index);
	if (StepsLeft > 0)
	{
		BeginMotionStep(TAG_WB_Motion_Countdown, Index);
	}
	else
	{
		// GO! never holds the play: it plays while the match starts.
		CancelMotionStep();
	}
}

void AWB_GameState_Base::MulticastCountdownStep_Implementation(int32 StepsLeft, int32 Seed, int32 VariantIndex)
{
	CountdownStepsLeft = StepsLeft;
	CountdownSeed = Seed;
	SetMotionPick(TAG_WB_Motion_Countdown, VariantIndex);
	OnCountdownStep.Broadcast(StepsLeft, Seed);
}

void AWB_GameState_Base::NotifyKickoff(bool bMatchStart)
{
	if (HasAuthority())
	{
		MulticastKickoff(bMatchStart);
	}
}

void AWB_GameState_Base::MulticastKickoff_Implementation(bool bMatchStart)
{
	bKickedOff = true;
	OnKickoff.Broadcast(bMatchStart);
}

void AWB_GameState_Base::NotifyGoal(int32 ScoringTeam, int32 Team0Score, int32 Team1Score, FVector BallLocation)
{
	if (HasAuthority())
	{
		const int32 Seed = FMath::Rand();
		const int32 Index = DrawMotionVariant(TAG_WB_Motion_Score, Seed);
		LastGoalTeam = ScoringTeam;
		MulticastGoal(ScoringTeam, Team0Score, Team1Score, BallLocation, Seed, Index);
		BeginMotionStep(TAG_WB_Motion_Score, Index);
	}
}

void AWB_GameState_Base::MulticastGoal_Implementation(int32 ScoringTeam, int32 Team0Score, int32 Team1Score, FVector_NetQuantize BallLocation, int32 Seed, int32 VariantIndex)
{
	// The event can arrive before the replicated scores and version: it carries them, so a listener always reads the new ones.
	ApplyMatchScores(Team0Score, Team1Score);
	SetMotionPick(TAG_WB_Motion_Score, VariantIndex);
	OnGoalScored.Broadcast(ScoringTeam, BallLocation, Seed);
}

void AWB_GameState_Base::NotifyBallOut(FVector BallLocation)
{
	if (HasAuthority())
	{
		const int32 Seed = FMath::Rand();
		const int32 Index = DrawMotionVariant(TAG_WB_Motion_Out, Seed);
		MulticastBallOut(BallLocation, Seed, Index);
		BeginMotionStep(TAG_WB_Motion_Out, Index);
	}
}

void AWB_GameState_Base::MulticastBallOut_Implementation(FVector_NetQuantize BallLocation, int32 Seed, int32 VariantIndex)
{
	SetMotionPick(TAG_WB_Motion_Out, VariantIndex);
	OnBallOut.Broadcast(BallLocation, Seed);
}

bool AWB_GameState_Base::NotifyGoalTransition(FVector BallLocation)
{
	if (!HasAuthority())
	{
		return false;
	}
	const int32 Seed = FMath::Rand();
	const int32 Index = DrawMotionVariant(TAG_WB_Motion_GoalTransition, Seed);
	if (Index == INDEX_NONE)
	{
		UE_LOG(LogWBSessionState, Log, TEXT("Match flow: no goal transition to play, plain fade."));
		return false;
	}
	MulticastGoalTransition(LastGoalTeam, BallLocation, Seed, Index);
	BeginMotionStep(TAG_WB_Motion_GoalTransition, Index);
	return true;
}

void AWB_GameState_Base::MulticastGoalTransition_Implementation(int32 ScoringTeam, FVector_NetQuantize BallLocation, int32 Seed, int32 VariantIndex)
{
	SetMotionPick(TAG_WB_Motion_GoalTransition, VariantIndex);
	OnGoalTransition.Broadcast(ScoringTeam, BallLocation, Seed);
}

// ---- Match flow ----

bool AWB_GameState_Base::GetMotionVariant(FGameplayTag Group, FWB_MotionVariant& OutVariant, int32& OutIndex) const
{
	OutVariant = FWB_MotionVariant();
	OutIndex = GetMotionPickIndex(Group);
	const UWB_MotionSet* MotionSet = OutIndex != INDEX_NONE ? UWB_UILibrary::GetMotionSet() : nullptr;
	if (!MotionSet || !MotionSet->GetVariant(Group, OutIndex, OutVariant))
	{
		OutIndex = INDEX_NONE;
		return false;
	}
	return true;
}

int32 AWB_GameState_Base::DrawMotionVariant(FGameplayTag Group, int32 Seed)
{
	const UWB_MotionSet* MotionSet = UWB_UILibrary::GetMotionSet();
	FWB_MotionVariant Variant;
	int32 Index = INDEX_NONE;
	if (!MotionSet || !MotionSet->PickVariant(Group, Seed, GetMotionPickIndex(Group), Variant, Index))
	{
		Index = INDEX_NONE;
	}
	// A failed draw keeps the last version as the one to avoid next time, but nothing plays now.
	if (Index != INDEX_NONE)
	{
		SetMotionPick(Group, Index);
		ForceNetUpdate();
	}
	return Index;
}

void AWB_GameState_Base::SetMotionPick(FGameplayTag Group, int32 Index)
{
	if (Index == INDEX_NONE)
	{
		return;
	}
	FWB_MotionPick* Found = MotionPicks.FindByPredicate([&Group](const FWB_MotionPick& Pick) { return Pick.Group == Group; });
	if (!Found)
	{
		Found = &MotionPicks.AddDefaulted_GetRef();
		Found->Group = Group;
	}
	Found->Index = Index;
}

int32 AWB_GameState_Base::GetMotionPickIndex(FGameplayTag Group) const
{
	const FWB_MotionPick* Found = MotionPicks.FindByPredicate([&Group](const FWB_MotionPick& Pick) { return Pick.Group == Group; });
	return Found ? Found->Index : INDEX_NONE;
}

float AWB_GameState_Base::ToGameSeconds(float RealSeconds) const
{
	const AWorldSettings* WorldSettings = GetWorldSettings();
	const float Dilation = WorldSettings ? WorldSettings->GetEffectiveTimeDilation() : 1.f;
	return FMath::Max(RealSeconds, 0.f) * FMath::Max(Dilation, UE_KINDA_SMALL_NUMBER);
}

void AWB_GameState_Base::BeginMotionStep(FGameplayTag Group, int32 Index)
{
	if (!HasAuthority())
	{
		return;
	}
	CancelMotionStep();
	PendingMotionGroup = Group;
	FTimerManager& Timers = GetWorldTimerManager();

	const UWB_MotionSet* MotionSet = Index != INDEX_NONE ? UWB_UILibrary::GetMotionSet() : nullptr;
	FWB_MotionVariant Variant;
	if (!MotionSet || !MotionSet->GetVariant(Group, Index, Variant))
	{
		// No sequence for this step: it ends at once (next frame, so the caller finishes its own chain first).
		UE_LOG(LogWBSessionState, Log, TEXT("Match flow: no version of %s to play, step skipped."), *Group.ToString());
		bMotionStepEnding = true;
		MotionStepTimer = Timers.SetTimerForNextTick(this, &AWB_GameState_Base::FinishMotionStep);
		return;
	}

	const UWB_MatchFlowSettings* Flow = UWB_MatchFlowSettings::GetMatchFlowSettings();
	const float Margin = Flow ? Flow->SequenceTimeoutMargin : 0.f;
	const float Timeout = ToGameSeconds(Variant.Duration + Margin);
	Timers.SetTimer(MotionStepTimer, FTimerDelegate::CreateUObject(this, &AWB_GameState_Base::EndMotionStep, false), Timeout, false);
}

void AWB_GameState_Base::ConfirmMotionFinished(FGameplayTag Group)
{
	if (HasAuthority() && !bMotionStepEnding && Group.IsValid() && Group == PendingMotionGroup)
	{
		EndMotionStep(true);
	}
}

void AWB_GameState_Base::EndMotionStep(bool bConfirmed)
{
	if (!PendingMotionGroup.IsValid() || bMotionStepEnding)
	{
		return;
	}
	if (!bConfirmed)
	{
		UE_LOG(LogWBSessionState, Warning, TEXT("Match flow: the host's screen did not confirm the end of %s in time, the match goes on (fallback delay)."), *PendingMotionGroup.ToString());
	}
	bMotionStepEnding = true;
	FTimerManager& Timers = GetWorldTimerManager();
	Timers.ClearTimer(MotionStepTimer);

	const UWB_MatchFlowSettings* Flow = UWB_MatchFlowSettings::GetMatchFlowSettings();
	const float Hold = ToGameSeconds(Flow ? Flow->GetHoldAfterSequence(PendingMotionGroup) : 0.f);
	// Never fire from inside the confirmation: the screen that confirmed is still handling the end of its sequence.
	if (Hold > 0.f)
	{
		Timers.SetTimer(MotionStepTimer, this, &AWB_GameState_Base::FinishMotionStep, Hold, false);
	}
	else
	{
		MotionStepTimer = Timers.SetTimerForNextTick(this, &AWB_GameState_Base::FinishMotionStep);
	}
}

void AWB_GameState_Base::FinishMotionStep()
{
	const FGameplayTag Group = PendingMotionGroup;
	PendingMotionGroup = FGameplayTag();
	bMotionStepEnding = false;
	MotionStepTimer.Invalidate();
	if (Group.IsValid())
	{
		OnMotionStepFinished.Broadcast(Group);
	}
}

void AWB_GameState_Base::CancelMotionStep()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MotionStepTimer);
	}
	PendingMotionGroup = FGameplayTag();
	bMotionStepEnding = false;
}

float AWB_GameState_Base::NotifyScreenFade(float ToAlpha)
{
	if (!HasAuthority())
	{
		return 0.f;
	}
	const UWB_MatchFlowSettings* Flow = UWB_MatchFlowSettings::GetMatchFlowSettings();
	if (!Flow)
	{
		return 0.f;
	}
	MulticastScreenFade(FMath::Clamp(ToAlpha, 0.f, 1.f), Flow->ScreenFadeDuration, Flow->ScreenFadeColor);
	return Flow->ScreenFadeDuration;
}

bool AWB_GameState_Base::GetGoalTransitionCover(float& OutCovered, float& OutUncovered) const
{
	OutCovered = 0.f;
	OutUncovered = 0.f;
	FWB_MotionVariant Variant;
	int32 Index = INDEX_NONE;
	if (PendingMotionGroup != TAG_WB_Motion_GoalTransition || !GetMotionVariant(TAG_WB_Motion_GoalTransition, Variant, Index))
	{
		return false;
	}
	const FWB_MotionCue* Covered = Variant.Cues.FindByPredicate([](const FWB_MotionCue& Cue) { return Cue.Moment == WB_GoalTransitionCues::Covered; });
	const FWB_MotionCue* Uncovered = Variant.Cues.FindByPredicate([](const FWB_MotionCue& Cue) { return Cue.Moment == WB_GoalTransitionCues::Uncovered; });
	if (!Covered || !Uncovered)
	{
		UE_LOG(LogWBSessionState, Warning, TEXT("Match flow: version %d of %s needs the cues Covered and Uncovered (Motion Set): plain fade timings used."),
			Index, *TAG_WB_Motion_GoalTransition.GetTag().ToString());
		return false;
	}
	OutCovered = Covered->Time;
	OutUncovered = FMath::Max(Uncovered->Time, Covered->Time);
	return true;
}

float AWB_GameState_Base::GetKickoffFadeOutDelay() const
{
	const UWB_MatchFlowSettings* Flow = UWB_MatchFlowSettings::GetMatchFlowSettings();
	float Covered = 0.f;
	float Uncovered = 0.f;
	if (!Flow || !GetGoalTransitionCover(Covered, Uncovered))
	{
		return 0.f;
	}
	return ToGameSeconds(Covered - Flow->ScreenFadeDuration);
}

float AWB_GameState_Base::GetKickoffBlackHold() const
{
	const UWB_MatchFlowSettings* Flow = UWB_MatchFlowSettings::GetMatchFlowSettings();
	if (!Flow)
	{
		return 0.f;
	}
	float Covered = 0.f;
	float Uncovered = 0.f;
	if (!GetGoalTransitionCover(Covered, Uncovered))
	{
		return Flow->KickoffBlackHoldDuration;
	}
	// The fade to black ends at Covered (or after one fade when Covered comes sooner); the fade back must end at Uncovered.
	const float Fade = Flow->ScreenFadeDuration;
	const float BlackStart = FMath::Max(Covered, Fade);
	return ToGameSeconds(Uncovered - Fade - BlackStart);
}

void AWB_GameState_Base::MulticastScreenFade_Implementation(float ToAlpha, float Duration, FLinearColor Color)
{
	// Each machine fades its own local cameras (a camera fade is never replicated by itself).
	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Controller = It->Get();
			if (Controller && Controller->IsLocalController() && Controller->PlayerCameraManager)
			{
				Controller->PlayerCameraManager->StartCameraFade(1.f - ToAlpha, ToAlpha, Duration, Color, false, true);
			}
		}
	}
	OnScreenFade.Broadcast(ToAlpha, Duration);
}

void AWB_GameState_Base::ApplyMatchScores(int32 Team0Score, int32 Team1Score)
{
	const TArray<int32> NewScores = { Team0Score, Team1Score };
	if (NewScores != MatchScores)
	{
		MatchScores = NewScores;
		OnRep_MatchScores();
	}
}

void AWB_GameState_Base::OnRep_MatchScores()
{
	OnMatchScoreChanged.Broadcast(GetMatchScore(0), GetMatchScore(1));
}

TArray<AWB_PlayerState*> AWB_GameState_Base::GetFieldPlayers(int32 TeamIndex) const
{
	TArray<AWB_PlayerState*> Players;
	for (const FWB_MatchFieldPlayer& Item : FieldPlayers)
	{
		if (Item.TeamIndex == TeamIndex && IsValid(Item.Player))
		{
			Players.Add(Item.Player);
		}
	}
	return Players;
}

void AWB_GameState_Base::SetFieldPlayers(const TArray<FWB_MatchFieldPlayer>& NewPlayers)
{
	if (HasAuthority() && NewPlayers != FieldPlayers)
	{
		FieldPlayers = NewPlayers;
		OnRep_FieldPlayers();
	}
}

void AWB_GameState_Base::OnRep_FieldPlayers()
{
	OnFieldPlayersChanged.Broadcast();
}

void AWB_GameState_Base::SetBallCarrier(AWB_PlayerState* NewCarrier)
{
	if (HasAuthority() && NewCarrier != BallCarrier)
	{
		BallCarrier = NewCarrier;
		OnRep_BallCarrier();
		ForceNetUpdate();
	}
}

void AWB_GameState_Base::OnRep_BallCarrier()
{
	OnBallCarrierChanged.Broadcast(BallCarrier);
}

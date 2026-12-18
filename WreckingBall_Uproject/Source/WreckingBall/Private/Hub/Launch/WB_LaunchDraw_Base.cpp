#include "Hub/Launch/WB_LaunchDraw_Base.h"

#include "Curves/CurveFloat.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Hub/Launch/WB_LaunchFlowComponent.h"
#include "Hub/Launch/WB_LaunchRulesData.h"
#include "UI/Kit/WB_UILibrary.h"
#include "UI/Motion/WB_UIMotion.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_LaunchDraw_Base)

DEFINE_LOG_CATEGORY_STATIC(LogWBLaunchDraw, Log, All);

namespace WBLaunchDraw
{
	/** Dots of "And the map is...". */
	constexpr int32 MaxDots = 3;
}

void UWB_LaunchDraw_Base::StartDraw()
{
	FrameIndex = INDEX_NONE;
	ShownDots = INDEX_NONE;
	bFollowing = true;
	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	if (Motion && !Motion->LaunchDrawSlowdown)
	{
		UE_LOG(LogWBLaunchDraw, Warning, TEXT("%s: Launch Draw Slowdown is empty, the frame goes straight to the winner."), *Motion->GetName());
	}
}

void UWB_LaunchDraw_Base::StopDraw()
{
	bFollowing = false;
}

void UWB_LaunchDraw_Base::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bFollowing)
	{
		return;
	}
	if (const UWB_LaunchFlowComponent* Flow = UWB_LaunchFlowComponent::GetLaunchFlow(this))
	{
		Refresh(*Flow);
	}
}

void UWB_LaunchDraw_Base::Refresh(const UWB_LaunchFlowComponent& Flow)
{
	const FWB_LaunchState& State = Flow.GetLaunchState();
	const UWB_LaunchRulesData* Rules = UWB_LaunchRulesData::GetLaunchRules();
	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	const AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!State.Players.IsValidIndex(State.WinnerIndex) || !Rules || !Motion || !GameState)
	{
		return;
	}

	const double RollStart = State.StepEndTime - Rules->DrawResultDuration - Rules->DrawRollDuration;
	const double Elapsed = FMath::Max(GameState->GetServerWorldTimeSeconds() - RollStart, 0.0);
	const bool bOver = Elapsed >= Rules->DrawRollDuration || !Motion->LaunchDrawSlowdown;

	// The frame starts on the first picture and makes whole turns: the last jump always lands on the winner.
	const int32 NumEntries = State.Players.Num();
	const int32 Turns = FMath::Max(FMath::DivideAndRoundUp(Motion->LaunchDrawMinJumps - State.WinnerIndex, NumEntries), 0);
	const int32 NumJumps = State.WinnerIndex + Turns * NumEntries;
	int32 NewFrame = State.WinnerIndex;
	if (!bOver)
	{
		const float Progress = Motion->LaunchDrawSlowdown->GetFloatValue(static_cast<float>(Elapsed / Rules->DrawRollDuration));
		NewFrame = FMath::Clamp(FMath::FloorToInt32(Progress * NumJumps), 0, NumJumps) % NumEntries;
	}
	if (NewFrame != FrameIndex)
	{
		FrameIndex = NewFrame;
		OnDrawFrameMoved(FrameIndex);
	}

	const float DotsPeriod = FMath::Max(Motion->LaunchDrawDotsPeriod, KINDA_SMALL_NUMBER);
	const int32 NewDots = bOver ? WBLaunchDraw::MaxDots : FMath::FloorToInt32(FMath::Frac(Elapsed / DotsPeriod) * (WBLaunchDraw::MaxDots + 1));
	if (NewDots != ShownDots)
	{
		ShownDots = NewDots;
		OnDrawDotsChanged(ShownDots);
	}

	if (bOver)
	{
		bFollowing = false;
		OnDrawWinnerShown(State.WinnerIndex);
	}
}

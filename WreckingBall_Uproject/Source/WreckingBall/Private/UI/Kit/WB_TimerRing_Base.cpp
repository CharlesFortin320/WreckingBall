#include "UI/Kit/WB_TimerRing_Base.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Kit/WB_UILibrary.h"
#include "UI/Motion/WB_MotionPlayer.h"
#include "UI/Motion/WB_UIMotion.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_TimerRing_Base)

void UWB_TimerRing_Base::NativeConstruct()
{
	Super::NativeConstruct();
	if (Ring)
	{
		RingMaterial = Ring->GetDynamicMaterial();
	}
	ApplyColor(NormalColorTag);
}

void UWB_TimerRing_Base::StartTimer(float EndServerTime, float TotalSeconds)
{
	EndTime = EndServerTime;
	Total = FMath::Max(TotalSeconds, 0.f);
	bRunning = true;
	bWarning = false;
	ShownSeconds = -1;
	ApplyColor(NormalColorTag);
	Refresh(GetSecondsLeft(), true);
}

void UWB_TimerRing_Base::StopTimer()
{
	bRunning = false;
}

float UWB_TimerRing_Base::GetSecondsLeft() const
{
	return bRunning ? static_cast<float>(FMath::Max(EndTime - GetNow(), 0.0)) : 0.f;
}

double UWB_TimerRing_Base::GetNow() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0;
	}
	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

void UWB_TimerRing_Base::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bRunning)
	{
		return;
	}
	const float Left = GetSecondsLeft();
	Refresh(Left, false);
	if (Left <= 0.f)
	{
		bRunning = false;
		OnTimerFinished.Broadcast();
	}
}

void UWB_TimerRing_Base::Refresh(float Left, bool bForce)
{
	// Guard against a zero length: the ring is then empty.
	const float Progress = Total > KINDA_SMALL_NUMBER ? FMath::Clamp(Left / Total, 0.f, 1.f) : 0.f;
	if (RingMaterial)
	{
		RingMaterial->SetScalarParameterValue(ProgressParameter, Progress);
	}

	const int32 Seconds = FMath::CeilToInt(Left);
	if (Seconds == ShownSeconds && !bForce)
	{
		return;
	}
	ShownSeconds = Seconds;
	if (SecondsText)
	{
		SecondsText->SetText(FText::AsNumber(Seconds));
	}
	OnTimerSecond.Broadcast(Seconds);

	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	if (!Motion || Seconds <= 0 || Left > Motion->TimerPulseThreshold)
	{
		return;
	}
	if (!bWarning)
	{
		bWarning = true;
		ApplyColor(WarnColorTag);
	}
	if (RingSize)
	{
		UWB_MotionPlayer::PlayWidgetTween(RingSize, EWB_WidgetTweenProperty::Scale, FVector2D(1.0, 1.0),
			FVector2D(Motion->TimerPulseScale, Motion->TimerPulseScale), Motion->TimerPulse, /*bPingPong*/ true);
	}
}

void UWB_TimerRing_Base::ApplyColor(const FGameplayTag& Tag)
{
	if (!RingMaterial || !Tag.IsValid())
	{
		return;
	}
	FLinearColor Color;
	if (UWB_UILibrary::GetUIColor(Tag, Color))
	{
		RingMaterial->SetVectorParameterValue(ColorParameter, Color);
	}
}

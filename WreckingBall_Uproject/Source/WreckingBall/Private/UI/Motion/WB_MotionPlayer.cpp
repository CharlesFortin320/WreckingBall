#include "UI/Motion/WB_MotionPlayer.h"

#include "Components/Widget.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/App.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_MotionPlayer)

DEFINE_LOG_CATEGORY_STATIC(LogWBMotion, Log, All);

UWB_MotionPlayer* UWB_MotionPlayer::PlayMotion(UObject* Owner, float Duration, bool bLoop, int32 Seed)
{
	if (Duration <= 0.f)
	{
		UE_LOG(LogWBMotion, Warning, TEXT("PlayMotion on %s: Duration must be above zero (check its Data Asset)."), *GetNameSafe(Owner));
		return nullptr;
	}
	const UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UWB_MotionSubsystem* Subsystem = GameInstance ? GameInstance->GetSubsystem<UWB_MotionSubsystem>() : nullptr;
	if (!Subsystem)
	{
		UE_LOG(LogWBMotion, Warning, TEXT("PlayMotion on %s: no game instance (designer preview or server). Nothing plays."), *GetNameSafe(Owner));
		return nullptr;
	}

	UWB_MotionPlayer* Player = NewObject<UWB_MotionPlayer>(Subsystem);
	Player->Owner = Owner;
	Player->Duration = Duration;
	Player->bLoop = bLoop;
	Player->Seed = Seed >= 0 ? Seed : FMath::Rand();
	Player->Stream.Initialize(Player->Seed);
	Player->LastStepTime = FPlatformTime::Seconds();
	Player->bPlaying = true;
	Subsystem->AddMotion(Player);
	return Player;
}

UWB_MotionPlayer* UWB_MotionPlayer::PlayWidgetShake(UWidget* Target, float Duration, float Amplitude, float Frequency)
{
	UWB_MotionPlayer* Player = PlayMotion(Target, Duration);
	if (Player)
	{
		Player->ShakeTarget = Target;
		Player->ShakeAmplitude = Amplitude;
		Player->ShakeFrequency = Frequency;
	}
	return Player;
}

UWB_MotionPlayer* UWB_MotionPlayer::PlayWidgetTween(UWidget* Target, EWB_WidgetTweenProperty Property, FVector2D From, FVector2D To, const FWB_UITween& Tween, bool bPingPong, bool bLoop)
{
	UWB_MotionPlayer* Player = PlayMotion(Target, Tween.Duration, bLoop);
	if (Player)
	{
		Player->TweenTarget = Target;
		Player->TweenProperty = Property;
		Player->TweenFrom = From;
		Player->TweenTo = To;
		Player->TweenTiming = Tween;
		Player->bTweenPingPong = bPingPong;
		Player->ApplyTween(false);
	}
	return Player;
}

void UWB_MotionPlayer::ApplyTween(bool bOver)
{
	UWidget* Target = TweenTarget.Get();
	if (!Target)
	{
		return;
	}
	float Alpha = bOver ? 1.f : GetAlpha();
	if (bTweenPingPong)
	{
		// Out to To in the first half, back to From in the second half.
		Alpha = Alpha < 0.5f ? Alpha * 2.f : (1.f - Alpha) * 2.f;
	}
	const float Eased = TweenTiming.Evaluate(Alpha);
	const FVector2D Value = TweenFrom + (TweenTo - TweenFrom) * Eased;
	switch (TweenProperty)
	{
	case EWB_WidgetTweenProperty::Scale:
		Target->SetRenderScale(Value);
		break;
	case EWB_WidgetTweenProperty::Translation:
		Target->SetRenderTranslation(Value);
		break;
	case EWB_WidgetTweenProperty::Opacity:
		Target->SetRenderOpacity(FMath::Clamp(static_cast<float>(Value.X), 0.f, 1.f));
		break;
	}
}

void UWB_MotionPlayer::ApplyShake(bool bOver)
{
	UWidget* Target = ShakeTarget.Get();
	if (!Target)
	{
		return;
	}
	float OffsetX = 0.f;
	if (!bOver && Duration > 0.f)
	{
		OffsetX = FMath::Sin(Elapsed * ShakeFrequency * UE_TWO_PI) * ShakeAmplitude * (1.f - Elapsed / Duration);
	}
	Target->SetRenderTranslation(FVector2D(OffsetX, 0.0));
}

void UWB_MotionPlayer::Stop(bool bSendFinished)
{
	if (!bPlaying)
	{
		return;
	}
	bPlaying = false;
	ApplyShake(true);
	if (bSendFinished)
	{
		OnFinished.Broadcast(this);
	}
}

float UWB_MotionPlayer::GetAlpha() const
{
	return Duration > 0.f ? FMath::Clamp(Elapsed / Duration, 0.f, 1.f) : 1.f;
}

bool UWB_MotionPlayer::Advance(float DeltaSeconds)
{
	if (!bPlaying)
	{
		return false;
	}
	if (!Owner.IsValid())
	{
		// The widget or actor is gone: stop quietly, nobody listens any more.
		bPlaying = false;
		return false;
	}

	const double Now = FPlatformTime::Seconds();
	Elapsed += FMath::Min(DeltaSeconds, static_cast<float>(Now - LastStepTime));
	LastStepTime = Now;
	if (Elapsed < Duration)
	{
		ApplyShake(false);
		ApplyTween(false);
		OnStep.Broadcast(this, GetAlpha(), Elapsed);
		return bPlaying;
	}
	if (bLoop)
	{
		Elapsed = FMath::Fmod(Elapsed, Duration);
		ApplyShake(false);
		ApplyTween(false);
		OnStep.Broadcast(this, GetAlpha(), Elapsed);
		return bPlaying;
	}

	Elapsed = Duration;
	ApplyShake(true);
	ApplyTween(true);
	OnStep.Broadcast(this, 1.f, Elapsed);
	if (bPlaying)
	{
		bPlaying = false;
		OnFinished.Broadcast(this);
	}
	return false;
}

void UWB_MotionSubsystem::AddMotion(UWB_MotionPlayer* Player)
{
	if (Player)
	{
		Motions.Add(Player);
	}
}

void UWB_MotionSubsystem::Deinitialize()
{
	Motions.Reset();
	Super::Deinitialize();
}

void UWB_MotionSubsystem::Tick(float DeltaTime)
{
	// Real frame time: FApp's delta is not dilated by slomo and keeps running while the game is paused (DeltaTime is the world's).
	const float RealDelta = static_cast<float>(FApp::GetDeltaTime());
	// Iterate on a copy: a step can start or stop other motions.
	const TArray<TObjectPtr<UWB_MotionPlayer>> Current = Motions;
	for (UWB_MotionPlayer* Player : Current)
	{
		if (Player && !Player->Advance(RealDelta))
		{
			Motions.Remove(Player);
		}
	}
}

TStatId UWB_MotionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWB_MotionSubsystem, STATGROUP_Tickables);
}

ETickableTickType UWB_MotionSubsystem::GetTickableTickType() const
{
	// The class default object never ticks; instances tick while they have motions (IsTickable).
	return HasAnyFlags(RF_ClassDefaultObject) ? ETickableTickType::Never : ETickableTickType::Conditional;
}

UWorld* UWB_MotionSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

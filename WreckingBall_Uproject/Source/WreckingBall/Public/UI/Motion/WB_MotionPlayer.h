#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "UObject/Object.h"
#include "UI/Motion/WB_UIMotion.h"
#include "WB_MotionPlayer.generated.h"

class UWB_MotionPlayer;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWB_OnMotionStep, UWB_MotionPlayer*, Player, float, Alpha, float, ElapsedSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnMotionFinished, UWB_MotionPlayer*, Player);

/**
 * One procedural animation played on real time (guide d'ergonomie, section 5; devis main-menu-hub and motion-ui): it keeps running while
 * the game is paused and ignores slomo. Start it with PlayMotion, bind OnStep to apply the value each frame (Alpha 0 to 1) and OnFinished.
 * Use a Widget Animation instead when the curve is fixed; use this player when the motion needs data or chance (shake, confetti, follow).
 */
UCLASS(BlueprintType)
class WRECKINGBALL_API UWB_MotionPlayer : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Plays a real-time motion owned by Owner (usually the widget): it stops by itself when Owner is destroyed.
	 * Bind OnStep and OnFinished right after the call: the first step comes at the next frame.
	 * @param Owner Object that owns the motion (a widget, an actor).
	 * @param Duration Length in seconds, read from a Data Asset (DA_UIMotion_Hub, DA_MotionSet). Must be above zero.
	 * @param bLoop True: starts again at the end (OnFinished is never sent; call Stop).
	 * @param Seed Seed of the random stream of this play (RandomInRange). Below zero: a new seed each play.
	 * @return The player, or None (with a warning in the log) when there is no game instance (editor designer) or Duration is not above zero.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Motion", meta = (DefaultToSelf = "Owner", AdvancedDisplay = "Seed"))
	static UWB_MotionPlayer* PlayMotion(UObject* Owner, float Duration, bool bLoop = false, int32 Seed = -1);

	/**
	 * Shakes Target sideways on real time (refusal feedback of WBP_BaseButton, also while the game is paused), then puts it back at its place.
	 * Offset X = sin(Elapsed * Frequency * 2 pi) * Amplitude * (1 - Elapsed / Duration), applied as the widget render translation.
	 * A new shake on the same widget should stop the previous one first (keep the returned player).
	 * @param Target Widget to shake (usually self). It owns the motion.
	 * @param Duration Length in seconds (WBP_BaseButton ShakeDuration). Must be above zero.
	 * @param Amplitude Largest sideways offset in Slate units (ShakeAmplitude).
	 * @param Frequency Back-and-forth moves per second (ShakeFrequency).
	 * @return The player (bind OnFinished if needed), or None when nothing can play (designer preview, Duration not above zero).
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Motion", meta = (DefaultToSelf = "Target"))
	static UWB_MotionPlayer* PlayWidgetShake(UWidget* Target, float Duration, float Amplitude, float Frequency);

	/**
	 * Tweens one render property of Target from From to To on real time (also while the game is paused), with the timing of Tween
	 * (a value of DA_UIMotion_Hub). Used by the hub UI kit instead of Widget Animations: focus scale, slides, fades, pulses.
	 * A new tween of the same property on the same widget should stop the previous one first (keep the returned player).
	 * @param Target Widget to animate. It owns the motion.
	 * @param Property Scale, Translation (Slate units) or Opacity (X only).
	 * @param From Value at the start.
	 * @param To Value at the end (with Ping Pong: value at the middle, then back to From).
	 * @param Tween Duration and easing, read from DA_UIMotion_Hub.
	 * @param bPingPong True: goes to To, then back to From within Duration (a pulse).
	 * @param bLoop True: starts again at the end (OnFinished is never sent; call Stop).
	 * @return The player (bind OnFinished if needed), or None when nothing can play (designer preview, Duration not above zero).
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Motion", meta = (DefaultToSelf = "Target", AdvancedDisplay = "bPingPong,bLoop"))
	static UWB_MotionPlayer* PlayWidgetTween(UWidget* Target, EWB_WidgetTweenProperty Property, FVector2D From, FVector2D To, const FWB_UITween& Tween, bool bPingPong = false, bool bLoop = false);

	/** Eased value of Alpha (0 to 1) with the easing of Tween. Can leave 0..1 with Back Out. */
	UFUNCTION(BlueprintPure, Category = "UI|Motion")
	static float EvaluateTween(const FWB_UITween& Tween, float Alpha) { return Tween.Evaluate(Alpha); }

	/** Stops the motion. bSendFinished: sends OnFinished once, as if it had ended. */
	UFUNCTION(BlueprintCallable, Category = "UI|Motion")
	void Stop(bool bSendFinished = false);

	/** True until the motion ends or is stopped. */
	UFUNCTION(BlueprintPure, Category = "UI|Motion")
	bool IsPlaying() const { return bPlaying; }

	/** Progress of the current loop, 0 to 1. */
	UFUNCTION(BlueprintPure, Category = "UI|Motion")
	float GetAlpha() const;

	/** Seconds since the start of the current loop, in real time. */
	UFUNCTION(BlueprintPure, Category = "UI|Motion")
	float GetElapsedSeconds() const { return Elapsed; }

	/** Random value in [Min, Max] from the stream of this play: the same seed gives the same sequence. */
	UFUNCTION(BlueprintCallable, Category = "UI|Motion")
	float RandomInRange(float Min, float Max) { return Stream.FRandRange(Min, Max); }

	/** Sent every frame while the motion plays, then once with Alpha 1 at the end. */
	UPROPERTY(BlueprintAssignable, Category = "UI|Motion")
	FWB_OnMotionStep OnStep;

	/** Sent once when a non-looping motion ends (or by Stop with bSendFinished). */
	UPROPERTY(BlueprintAssignable, Category = "UI|Motion")
	FWB_OnMotionFinished OnFinished;

	/** Seed of the random stream of this play. */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Motion")
	int32 Seed = 0;

	/** Advances the motion by DeltaSeconds of real time; false once it is over. Called by UWB_MotionSubsystem. */
	bool Advance(float DeltaSeconds);

private:
	/** Applies the shake offset of the current time to ShakeTarget (zero once the motion is over). */
	void ApplyShake(bool bOver);

	/** Applies the tween value of the current time to TweenTarget (the end value once the motion is over). */
	void ApplyTween(bool bOver);

	TWeakObjectPtr<UObject> Owner;
	TWeakObjectPtr<UWidget> TweenTarget;
	EWB_WidgetTweenProperty TweenProperty = EWB_WidgetTweenProperty::Scale;
	FVector2D TweenFrom = FVector2D::ZeroVector;
	FVector2D TweenTo = FVector2D::ZeroVector;
	/** Timing of the tween (UPROPERTY: keeps its optional curve referenced). */
	UPROPERTY(Transient)
	FWB_UITween TweenTiming;
	bool bTweenPingPong = false;
	TWeakObjectPtr<UWidget> ShakeTarget;
	float ShakeAmplitude = 0.f;
	float ShakeFrequency = 0.f;
	FRandomStream Stream;
	float Duration = 0.f;
	float Elapsed = 0.f;
	bool bLoop = false;
	bool bPlaying = false;
	/** Platform time of the last step (of PlayMotion at first): a step never counts more than the time really spent since, so a long frame that started before the motion (level load) is not counted. */
	double LastStepTime = 0.0;
};

/** Ticks the real-time motions of the game instance (UWB_MotionPlayer), also while the game is paused. */
UCLASS()
class WRECKINGBALL_API UWB_MotionSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/** Adds a motion to tick until it ends. */
	void AddMotion(UWB_MotionPlayer* Player);

	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override { return Motions.Num() > 0; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual UWorld* GetTickableGameObjectWorld() const override;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWB_MotionPlayer>> Motions;
};

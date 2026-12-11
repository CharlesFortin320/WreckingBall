#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "UObject/Object.h"
#include "WB_MotionPlayer.generated.h"

class UWB_MotionPlayer;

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
	TWeakObjectPtr<UObject> Owner;
	FRandomStream Stream;
	float Duration = 0.f;
	float Elapsed = 0.f;
	bool bLoop = false;
	bool bPlaying = false;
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

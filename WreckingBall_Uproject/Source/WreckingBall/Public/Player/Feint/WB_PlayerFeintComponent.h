#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "GameplayTagContainer.h"
#include "WB_PlayerFeintComponent.generated.h"

class ACharacter;
class APlayerController;
class UWB_BallDribbleComponent;
class UWB_PlayerCommandComponent;
class UWB_PlayerFeintProfile;
class UWB_PlayerStateComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnFeintStarted, bool, bClockwise);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnFeintFinished, bool, bCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnFeintSurfaceHit, AActor*, HitActor, FVector, HitNormal);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWB_OnFeintBufferedKick, float, HeldSeconds, bool, bReleased);

/**
 * Feint of the ball carrier (devis feinte, 2026-11-29). The Dash button while holding the ball feints instead of dashing:
 * the player moves FeintDistance along the stick (camera-relative, like every move; stick at rest: straight ahead) in FeintDuration,
 * makes one full turn driven by the code (clockwise when the feint goes right of the enemy in front, or of the facing; counterclockwise on the left)
 * and ends facing the feint direction. The ball stays at the feet (locked dribble). No Root Motion: the montage is cosmetic.
 * During the immunity window (share of the turn), a Dash bounces off (UWB_PlayerHitComponent::TryDeflectDash) and small thrown objects do nothing;
 * a Medium or bigger thrown object knocks the player Down at any time of the feint. A wall or a big object stops the feint with a bounce (Recoiling,
 * no damage, OnFeintSurfaceHit for the wobble); a standing player is walked around. A kick or a pass pressed during the feint is remembered and executed
 * FeintActionBufferDelay after the end. Single command for humans and bots: RequestFeint / RequestFeintToward (UWB_PlayerCommandComponent::Feint for bots).
 * Added to BP_GenericCharacter next to UWB_PlayerStateComponent. The energy is handled by the Blueprint from OnFeintStarted (FeintEnergyCost).
 */
UCLASS(Blueprintable, ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_PlayerFeintComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_PlayerFeintComponent();

	/** Feint tuning (DA_PlayerFeint_Default). Required: empty, the feint is refused and a warning is logged. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PlayerFeint")
	TObjectPtr<UWB_PlayerFeintProfile> FeintProfile;

	/** Draws the feint direction, the turn axis and the immunity window (development builds only). Off by default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bDebugDrawFeint = false;

	/** Called when a feint started (state Feinting entered). bClockwise: turn direction (for the mirrored animation). Hook for the energy cost and the bar. */
	UPROPERTY(BlueprintAssignable, Category = "PlayerFeint")
	FWB_OnFeintStarted OnFeintStarted;

	/** Called when the feint is over. bCompleted: it went to the end (back to Free); false when a hit, a wall, a goal or Disabled cut it short. */
	UPROPERTY(BlueprintAssignable, Category = "PlayerFeint")
	FWB_OnFeintFinished OnFeintFinished;

	/**
	 * Called when the feint bounced off a surface (wall, destructible, big object): the player is already Recoiling. No damage is dealt:
	 * bind it to start the wobble of a destructible (WB_WobbleComponent, FeintWobbleDamage of the profile).
	 */
	UPROPERTY(BlueprintAssignable, Category = "PlayerFeint")
	FWB_OnFeintSurfaceHit OnFeintSurfaceHit;

	/**
	 * Called to execute a kick pressed during the feint, FeintActionBufferDelay after its end. The Blueprint starts the kick (RequestKickOrThrow) with the charge
	 * of HeldSeconds already accumulated, then releases it at once when bReleased (the button was released meanwhile). Still held: the normal release ends it.
	 */
	UPROPERTY(BlueprintAssignable, Category = "PlayerFeint|Buffer")
	FWB_OnFeintBufferedKick OnBufferedKick;

	/** Feint request of a human (Dash button while holding the ball): along the last move input (camera-relative stick); at rest, straight ahead. Returns true when the feint started. */
	UFUNCTION(BlueprintCallable, Category = "PlayerFeint", meta = (ReturnDisplayName = "Started"))
	bool RequestFeint();

	/**
	 * Feint request along WorldDirection (flattened; zero: straight ahead). Used by the bots (UWB_PlayerCommandComponent::Feint).
	 * Refused (false) without the ball, for the goalkeeper, while exhausted, during a feint or its cooldown, or when the state table refuses Feinting.
	 */
	UFUNCTION(BlueprintCallable, Category = "PlayerFeint", meta = (ReturnDisplayName = "Started"))
	bool RequestFeintToward(FVector WorldDirection);

	/** True when RequestFeint would start a feint now (ball, state, energy, cooldown, not the goalkeeper). Lets a bot skip a feint that cannot work. */
	UFUNCTION(BlueprintPure, Category = "PlayerFeint")
	bool CanFeintNow() const;

	/** True during the feint (state Feinting, move and turn running). */
	UFUNCTION(BlueprintPure, Category = "PlayerFeint")
	bool IsFeinting() const { return bFeinting; }

	/** True while the immunity window of the turn is open (FeintImmunityStart to FeintImmunityEnd): Dashes bounce off, small thrown objects do nothing. */
	UFUNCTION(BlueprintPure, Category = "PlayerFeint")
	bool IsFeintInvulnerable() const { return bFeinting && bInvulnerable; }

	/** Turn direction of the current (or last) feint: true clockwise (seen from above), false counterclockwise. */
	UFUNCTION(BlueprintPure, Category = "PlayerFeint")
	bool IsFeintClockwise() const { return RotationSign > 0.f; }

	/** Progress of the current feint, 0..1 of FeintDuration. 0 when not feinting. */
	UFUNCTION(BlueprintPure, Category = "PlayerFeint")
	float GetFeintProgress() const;

	/** Kick button pressed: remembered when the player is feinting (returns true, the kick must not start now). False: not taken, the kick goes on normally. */
	UFUNCTION(BlueprintCallable, Category = "PlayerFeint|Buffer", meta = (ReturnDisplayName = "Buffered"))
	bool BufferKickPress();

	/** Kick button released: true when it belongs to a remembered kick not executed yet (the release is remembered too). False: normal release. */
	UFUNCTION(BlueprintCallable, Category = "PlayerFeint|Buffer", meta = (ReturnDisplayName = "Buffered"))
	bool BufferKickRelease();

	/** Pass button pressed (UWB_TeamRosterComponent::SwitchOrPass): remembered when the player is feinting. True: taken, nothing else happens now. */
	bool BufferPassPress(APlayerController* PlayerController);

	/** Pass button released (UWB_TeamRosterComponent::ReleaseSwitchOrPass): true when it belongs to a remembered pass not executed yet. */
	bool BufferPassRelease(APlayerController* PlayerController);

	/** The feint profile (FeintProfile). Null when it is not assigned (a warning is logged once; the feint is then refused). */
	UFUNCTION(BlueprintPure, Category = "PlayerFeint")
	const UWB_PlayerFeintProfile* GetActiveFeintProfile() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UWB_PlayerStateComponent> PlayerState;

	UPROPERTY(Transient)
	TObjectPtr<UWB_PlayerCommandComponent> Commands;

	UPROPERTY(Transient)
	TObjectPtr<UWB_BallDribbleComponent> Dribble;

	/** Missing FeintProfile already reported. */
	mutable bool bWarnedNoProfile = false;

	// ---- Current feint ----

	bool bFeinting = false;
	bool bInvulnerable = false;
	float Elapsed = 0.f;
	float Duration = 0.f;
	float DistanceDone = 0.f;
	float LastDistanceShare = 0.f;
	bool bBallTouchPlayed = false;

	/** Flat feint direction, start facing (yaw), total turn in degrees (signed 360 plus the correction to the feint direction), +1 clockwise / -1. */
	FVector FeintDirection = FVector::ForwardVector;
	float StartYaw = 0.f;
	float TotalTurn = 0.f;
	float RotationSign = 1.f;

	/** Pivot on the ball (bFeintPivotOnBall and a dribbled ball): start of the ball path (flat), and the player offset from the ball at the start (closed during FeintPivotEnterShare). */
	bool bPivotOnBall = false;
	FVector BallOrigin = FVector::ZeroVector;
	FVector PivotOffset = FVector::ZeroVector;

	/** Dynamic montage of the key pose (FeintPoseAnim), and whether its blend out already started. */
	TWeakObjectPtr<class UAnimMontage> PoseMontage;
	bool bPoseBlendingOut = false;

	/** Stops the key pose montage, blending out over BlendOutTime. */
	void StopPoseMontage(float BlendOutTime);

	/** Flat velocity of the feint over the last frame (cm/s), given to the dribble and to the exit blend. */
	FVector FeintVelocity = FVector::ZeroVector;

	/** Earliest game time of the next feint (FeintCooldown after the end of the last one). */
	double NextFeintTime = 0.0;

	/** Actors the capsule ignores during the feint (own ball, small objects walked through), restored at the end. */
	TArray<TWeakObjectPtr<AActor>> IgnoredActors;

	/** Rotation settings before the feint, restored at the end. */
	bool bOrientRotationToMovementBefore = false;
	bool bUseControllerDesiredRotationBefore = false;
	bool bUseControllerRotationYawBefore = false;

	/** Set while the component itself changes the state (end of the feint), so the state handler does not treat it as an interruption. */
	bool bChangingStateItself = false;

	// ---- Exit blend ----

	bool bExitBlending = false;
	float ExitElapsed = 0.f;
	FVector ExitVelocity = FVector::ZeroVector;

	// ---- Buffered kick / pass ----

	enum class EBufferedAction : uint8 { None, Kick, Pass };
	EBufferedAction BufferedAction = EBufferedAction::None;
	double BufferPressTime = 0.0;
	double BufferReleaseTime = 0.0;
	bool bBufferReleased = false;
	TWeakObjectPtr<APlayerController> BufferedPassController;
	FTimerHandle BufferTimer;

	/** Clears the remembered action and its timer. */
	void ClearBuffer();

	/** Starts the FeintActionBufferDelay timer of the remembered action (the player is back to Free). */
	void ScheduleBuffer();

	/** Executes the remembered kick or pass (still holding the ball, Free). */
	void ExecuteBuffer();

	// ---- Feint steps ----

	/** Shared checks of CanFeintNow, without the state table. */
	bool PassesFeintRules() const;

	/** Starts a feint along the flat Direction (zero: straight ahead). */
	bool StartFeint(const FVector& Direction);

	/** Turn axis: flat direction to the closest enemy in the front cone, or the facing. */
	FVector FindTurnAxis() const;

	/** Moves the capsule by Delta (swept): walks around a standing player, ignores small objects, bounces off a wall. Returns false when the feint was stopped (bounce). */
	bool MoveFeint(const FVector& Delta);

	/** Ends the feint: restores the movement, the rotation settings, the collision and the dribble. bReturnToFree: completed (Free, exit blend, buffer). */
	void EndFeint(bool bReturnToFree);

	/** Exit blend, every frame before the movement component: from the feint speed to the normal speed along the stick. */
	void TickExitBlend(float DeltaTime);

	/** Ignores Actor when the capsule moves, until the end of the feint. */
	void IgnoreDuringFeint(AActor* Actor);

	/** Refreshes the tick: on during a feint or the exit blend. */
	void RefreshTickEnabled();

	UFUNCTION()
	void HandlePlayerStateChanged(FGameplayTag OldState, FGameplayTag NewState);
};

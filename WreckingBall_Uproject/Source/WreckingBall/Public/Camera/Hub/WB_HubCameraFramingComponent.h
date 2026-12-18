#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WB_HubCameraFramingComponent.generated.h"

class APawn;
class UWB_HubCameraProfile;

/**
 * Framing of the hub camera (devis hub-3-camera, step C1). Part of AWB_SoccerCamera_Base, which calls UpdateFraming every frame in
 * Camera.Mode.HubLocalPlayers. Computed on each machine for its own local players; never the ball, never the players of the other machines.
 * - P1 (first local player) is always framed. The other local players are framed while the image can hold them together with P1 at
 *   MaxDistance; a player too far from P1 is left out and the camera goes on with the others.
 * - A player counts once it is in the house (Hub.Presence.Present): not during its entry, nor once it leaves.
 * - The framing is frozen while the pause menu of the machine is open.
 * Debug: WB.HubCamera.Debug 1.
 */
UCLASS(ClassGroup = (WreckingBall))
class WRECKINGBALL_API UWB_HubCameraFramingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_HubCameraFramingComponent();

	/**
	 * Moves the framing one frame forward. Aspect: width / height of the image. OutFocus: point on the ground at the center of the image;
	 * OutDistance: distance of the camera to it. False when there is nothing to frame yet (no character of P1): keep the camera where it is.
	 */
	bool UpdateFraming(const UWB_HubCameraProfile& Profile, float Aspect, float DeltaSeconds, FVector& OutFocus, float& OutDistance);

	/** True when Pawn is one of the local players the hub camera frames now. */
	UFUNCTION(BlueprintPure, Category = "Hub Camera")
	bool IsPawnFramed(const APawn* Pawn) const;

	/** True while the hub camera frames the players (updated in the last moments, with a character of P1). */
	bool IsRunning() const;

	/** True while the pause menu of this machine is open. */
	bool IsPaused() const;

	/** Settings of the last update. None before the first one. */
	const UWB_HubCameraProfile* GetProfile() const { return LastProfile.Get(); }

	/** Middle of the framed players. */
	FVector GetGroupCenter() const;

	/** True when a character at Location fits in the perimeter with the framed players. */
	bool FitsWithGroup(const FVector& Location) const;

	/**
	 * Perimeter of the leash for Pawn: where its center may go, on the axes of the screen (ToScreenAxes), so that it fits with the other framed
	 * players at MaxDistance, minus RejoinMargin (a small step of P1 does not leave it out). False before the first update.
	 */
	bool GetLeashRange(const APawn* Pawn, FVector2D& OutMin, FVector2D& OutMax) const;

	/** World vector or point on the ground axes of the screen: X toward the top of the screen, Y toward the right. */
	FVector2D ToScreenAxes(const FVector& World) const;

	/** Inverse of ToScreenAxes, at height Z. */
	FVector ToWorld(const FVector2D& Ground, double Z) const;

	/** Characters of the local players present in the house, P1 first. Empty without a character of P1. */
	void GatherLocalPawns(TArray<APawn*>& OutPawns) const;

private:

	/** Keeps P1 and every other pawn that fits with it at MaxDistance, the framed ones first, then the closest to P1. */
	void SelectFramedPawns(const UWB_HubCameraProfile& Profile, float Aspect, const TArray<APawn*>& Pawns, TArray<APawn*>& OutFramed) const;

	void DrawDebug(const UWB_HubCameraProfile& Profile, float Aspect, const TArray<APawn*>& LocalPawns, float WantedDistance) const;

	/** Settings, image ratio and time of the last update. */
	TWeakObjectPtr<const UWB_HubCameraProfile> LastProfile;
	float LastAspect = 1.f;
	double LastUpdateTime = -1.0;

	/** Pawns framed at the last update. */
	TArray<TWeakObjectPtr<APawn>> FramedPawns;

	/** Target of the focus after the dead zone. */
	FVector HeldTarget = FVector::ZeroVector;

	/** Smoothed focus and distance (what the camera shows). */
	FVector Focus = FVector::ZeroVector;
	float Distance = 0.f;

	/** Look-ahead in front of P1 alone: last walk direction, smoothed offset. */
	FVector WalkDirection = FVector::ZeroVector;
	FVector LookAhead = FVector::ZeroVector;

	/** Seconds since a player joined or left the framing. */
	float TimeSinceGroupChange = 0.f;

	/** False until the first update: the camera starts on its target without a move. */
	bool bStarted = false;
};

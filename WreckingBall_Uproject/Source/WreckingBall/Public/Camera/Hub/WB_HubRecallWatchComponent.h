#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WB_HubRecallWatchComponent.generated.h"

class APlayerController;
class AWB_PlayerState;
class USoundBase;
class UWB_HubCameraFramingComponent;
class UWB_HubCameraProfile;
class UWB_HubRecallBadges_Base;

/**
 * Local side of the return to the center of the hub (devis hub-3-camera, step C3). Part of AWB_SoccerCamera_Base, on each machine for its own
 * local players; called every frame in Camera.Mode.HubLocalPlayers.
 * - A player left out of the framing (P2 to P4, present in the house) for RecallDelay seconds is sent back: request to the server (UWB_HubRecallComponent).
 * - Meanwhile its badge waits at the edge of the image; then it slides to the arrival point with a sound, and the character appears there with another one.
 * - Delay back to zero: player framed again, station used on this machine, launch in progress. Delay and slide frozen: pause menu open.
 * Settings: Hub Camera|Recall of UWB_HubCameraProfile, Recall of UWB_UIMotion.
 */
UCLASS(ClassGroup = (WreckingBall))
class WRECKINGBALL_API UWB_HubRecallWatchComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_HubRecallWatchComponent();

	/** Framing that tells who is out. Set by AWB_SoccerCamera_Base. */
	void SetFraming(UWB_HubCameraFramingComponent* InFraming) { Framing = InFraming; }

	/** One frame: delays, requests, badges and sounds. */
	void UpdateRecalls(const UWB_HubCameraProfile& Profile, float DeltaSeconds);

	/** Ends every slide at once and forgets the delays (the hub camera stops). */
	void StopRecalls();

	/** Seconds PlayerState has been out of the framing, 0 when it is in. */
	UFUNCTION(BlueprintPure, Category = "Hub Camera")
	float GetAwayTime(const AWB_PlayerState* PlayerState) const;

	/** The badges shown by this component (position of each badge, for an effect that follows it). None before the first one. */
	UFUNCTION(BlueprintPure, Category = "Hub Camera")
	UWB_HubRecallBadges_Base* GetBadges() const { return Badges; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FRecallState
	{
		/** Seconds out of the framing. */
		float AwayTime = 0.f;
		/** The character is hidden and its badge slides. */
		bool bSliding = false;
		float SlideTime = 0.f;
		/** Start of the slide and last position of the badge, in UI units. */
		FVector2D SlideStart = FVector2D::ZeroVector;
		FVector2D BadgePosition = FVector2D::ZeroVector;
		bool bHasBadgePosition = false;
		/** Arrival point of the running slide. */
		FVector Target = FVector::ZeroVector;
		/** Time before the next request to the server. */
		float RequestCooldown = 0.f;
	};

	/** Player in the house: delay when it is out of the framing, waiting badge, request. */
	void UpdateAway(const UWB_HubCameraProfile& Profile, const APlayerController* Controller, AWB_PlayerState* PlayerState, FRecallState& State, bool bMayRecall, bool bPaused, float DeltaSeconds);

	/** Player hidden by the server: slide of the badge to the arrival point. */
	void UpdateSlide(const UWB_HubCameraProfile& Profile, const APlayerController* Controller, AWB_PlayerState* PlayerState, FRecallState& State, bool bPaused, float DeltaSeconds);

	/** Creates the badge layer on first use. */
	bool EnsureBadges(const UWB_HubCameraProfile& Profile);

	/** True while a local player of this machine uses a station. */
	bool IsStationUsed() const;

	/** Plays Sound, or warns once that Setting is empty. */
	void PlayRecallSound(USoundBase* Sound, const TCHAR* Setting);

	UPROPERTY(Transient)
	TObjectPtr<UWB_HubCameraFramingComponent> Framing;

	UPROPERTY(Transient)
	TObjectPtr<UWB_HubRecallBadges_Base> Badges;

	TMap<TWeakObjectPtr<AWB_PlayerState>, FRecallState> States;

	/** Settings already reported as missing. */
	TSet<FString> WarnedSettings;
};

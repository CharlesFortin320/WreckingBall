#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WB_HubLeashComponent.generated.h"

class APawn;
class UWB_HubCameraFramingComponent;

/**
 * Leash of the hub (devis hub-3-camera, step C2). Part of AWB_SoccerCamera_Base, on each machine for its own local players.
 * P2, P3 and P4 cannot walk out of the perimeter of the hub camera (UWB_HubCameraFramingComponent::GetLeashRange); P1 is never held.
 * - Walk and sprint: FilterMoveInput (AWB_PlayerController) slows the part of the input that goes toward the edge.
 * - Dash and dive: LimitDistance shortens them when they start.
 * - Anything else (feint, slide): the character is put back at the edge after its move, every frame.
 * A hit (Stunned, Down) may still send a player out. A player already out may come back, never go farther; it is never pulled.
 * The ground ring of a player who pushes against the edge pulses (UWB_GroundRingComponent::SetEdgePulse).
 * Settings: Hub Camera|Leash of UWB_HubCameraProfile.
 */
UCLASS(ClassGroup = (WreckingBall))
class WRECKINGBALL_API UWB_HubLeashComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_HubLeashComponent();

	/** Framing that gives the perimeter. Set by AWB_SoccerCamera_Base. */
	void SetFraming(UWB_HubCameraFramingComponent* InFraming) { Framing = InFraming; }

	/** True when the leash holds Pawn now: local player of this machine other than P1, present in the house, hub camera running. */
	UFUNCTION(BlueprintPure, Category = "Hub Camera")
	bool IsLeashed(const APawn* Pawn) const;

	/** Distance in cm Pawn may travel along Direction (world, flat) before the edge, at most Distance. Distance unchanged outside the hub and for a player the leash does not hold. */
	UFUNCTION(BlueprintPure, Category = "Hub Camera")
	static float LimitDistance(const APawn* Pawn, FVector Direction, float Distance);

	/** Slows the movement input of Pawn of this frame when it goes toward the edge. Called by the PlayerController once its inputs are read. */
	static void FilterMoveInput(APawn* Pawn);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Leash of the shared camera of this machine. None outside a map with the shared camera. */
	static UWB_HubLeashComponent* Find(const APawn* Pawn);

	/** Puts Pawn back when its move of this frame crossed the edge. */
	void HoldPawn(APawn* Pawn);

	/** Turns the pulse of the ground ring of Pawn on or off. */
	void SetEdgePulse(APawn* Pawn, bool bActive) const;

	UPROPERTY(Transient)
	TObjectPtr<UWB_HubCameraFramingComponent> Framing;

	/** Position of each held pawn at the end of the previous frame. */
	TMap<TWeakObjectPtr<APawn>, FVector> LastLocations;

	/** Pawns whose input pushed against the edge this frame. */
	TArray<TWeakObjectPtr<APawn>> PushingPawns;
};

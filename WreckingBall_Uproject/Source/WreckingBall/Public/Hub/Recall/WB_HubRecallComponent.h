#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WB_HubRecallComponent.generated.h"

class ACharacter;
class APlayerController;
class AWB_HubGameMode;
class AWB_PlayerState;

/**
 * Server side of the return to the center of the hub (devis hub-3-camera, step C3), on AWB_HubGameMode.
 * The machine of the player asks (UWB_PlayerRequestComponent::RequestHubRecall) with the center of its group. The server cancels the current
 * action, drops the held object in place, hides the character (Hub.Presence.Recalled) and chooses the arrival point; at the end of the slide
 * (RequestFinishHubRecall) the character appears there, standing, and the player gets the control back.
 * Arrival point: the center, else the closest point on the NavMesh with room for the character, reachable on foot by a player of the group, with
 * no wall between them. Nothing found, even farther: the PlayerStart of the house, with a warning. Two players never get the same point.
 * Search radius: RecallSearchRadius of UWB_HubCameraProfile.
 */
UCLASS(ClassGroup = (WreckingBall))
class WRECKINGBALL_API UWB_HubRecallComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_HubRecallComponent();

	/** Sends Player back near Center, or chooses another arrival point when it is already on its way. Refused for P1, in a station, and while the hub is not free. */
	bool RequestRecall(APlayerController* Player, const FVector& Center);

	/** Makes Player appear at its arrival point. The point was taken meanwhile: chooses another one and returns false, unless bForce (appears at the new one at once). */
	bool FinishRecall(APlayerController* Player, bool bForce);

	/** Ends every return at once (a station opens, a match is proposed). */
	void FinishAllRecalls();

private:
	/** Location of the character (capsule center) near Center. Always gives one (PlayerStart in the last resort). */
	FVector FindArrivalPoint(const APlayerController* Player, const ACharacter* Character, const FVector& Center) const;

	/** True when Character fits at Location: nothing in its capsule, and not the arrival point of another player. */
	bool IsFree(const ACharacter* Character, const FVector& Location) const;

	/** True when no wall stands between the heads of a character at From and one at To. */
	bool IsSameRoom(const ACharacter* Character, const FVector& From, const FVector& To) const;

	AWB_HubGameMode* GetHubGameMode() const;

	/** Center of the group given by the last request of each player on its way. */
	TMap<TWeakObjectPtr<AWB_PlayerState>, FVector> Centers;
};

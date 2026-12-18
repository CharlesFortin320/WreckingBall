#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Templates/SubclassOf.h"
#include "WB_HubCameraProfile.generated.h"

class USoundBase;
class UWB_HubRecallBadges_Base;

/**
 * Settings of the hub camera (devis hub-3-camera, Camera.Mode.HubLocalPlayers): framing of the local players of the machine, leash of P2 to P4, return to the center.
 * Asset: DA_HubCameraProfile_Default, set on the HubCameraProfile variable of BP_SoccerCamera.
 * The aspect ratio of the image and the rise from the welcome screen stay in DA_SoccerCamera_Default.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Camera"))
class WRECKINGBALL_API UWB_HubCameraProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Downward angle of the camera in degrees (negative looks down). Never changes in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|View", meta = (ClampMin = "-89", ClampMax = "-30", Units = "Degrees"))
	float Pitch = -70.f;

	/** Direction the camera looks at, seen from above, in degrees. Never changes in game: it decides which side of the house is the top of the screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|View", meta = (ClampMin = "-180", ClampMax = "180", Units = "Degrees"))
	float Yaw = 0.f;

	/** Horizontal field of view in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|View", meta = (ClampMin = "5", ClampMax = "120", Units = "Degrees"))
	float FieldOfView = 60.f;

	/** Closest distance in cm between the camera and the point it frames: the distance when P1 is alone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Framing", meta = (ClampMin = "100", Units = "Centimeters"))
	float MinDistance = 2200.f;

	/** Farthest distance in cm. A local player who does not fit in the image with P1 at this distance is left out of the framing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Framing", meta = (ClampMin = "100", Units = "Centimeters"))
	float MaxDistance = 3500.f;

	/** Margin in cm kept on the ground around each framed character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Framing", meta = (ClampMin = "0", Units = "Centimeters"))
	float CharacterPadding = 150.f;

	/** Share of the image kept free at each edge (0.08 = 8% on the left, right, top and bottom). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Framing", meta = (ClampMin = "0", ClampMax = "0.4"))
	float SafeZoneMargin = 0.08f;

	/** A player left out of the framing comes back in it only when the needed distance is this share under MaxDistance (0.05 = 5%). Avoids a camera that hesitates at the limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Framing", meta = (ClampMin = "0", ClampMax = "0.5"))
	float RejoinMargin = 0.05f;

	/** P1 alone: how far in cm the camera looks ahead of P1, in its walk direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Look Ahead", meta = (ClampMin = "0", Units = "Centimeters"))
	float SoloLookAhead = 200.f;

	/** P1 alone: the look-ahead direction changes only above this speed in cm/s. Slower, the camera keeps the last direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Look Ahead", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float LookAheadMinSpeed = 50.f;

	/** P1 alone: how fast the look-ahead follows a change of direction, per second. Lower = softer. 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Look Ahead", meta = (ClampMin = "0"))
	float LookAheadSpeed = 3.f;

	/** How fast the camera moves to the center of the framed players, per second. Higher = tighter follow. 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Follow", meta = (ClampMin = "0"))
	float PositionLagSpeed = 5.f;

	/** How fast the camera moves back when the players spread, per second. Keep it fast: a player must not leave the image. 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Follow", meta = (ClampMin = "0"))
	float ZoomOutSpeed = 4.f;

	/** How fast the camera moves closer when the players gather, per second. 0 = at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Follow", meta = (ClampMin = "0"))
	float ZoomInSpeed = 1.5f;

	/** The camera ignores moves of its target smaller than this, in cm: it does not shake when a player shuffles on the spot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Follow", meta = (ClampMin = "0", Units = "Centimeters"))
	float DeadZone = 20.f;

	/** Seconds the camera takes to get back to full speed when a player joins or leaves the framing: the move starts softly instead of jumping. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Follow", meta = (ClampMin = "0", Units = "Seconds"))
	float GroupChangeBlendTime = 0.6f;

	/** Distance in cm before the edge of the perimeter where P2, P3 and P4 start to slow down. The size of the perimeter comes from MaxDistance, SafeZoneMargin and RejoinMargin. P1 is never held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Leash", meta = (ClampMin = "0", Units = "Centimeters"))
	float LeashSlowdownDistance = 200.f;

	/** The ground ring of a player pulses when it pushes toward the edge of the perimeter closer than this, in cm. 0 = no signal. The look of the pulse is in DA_GroundRing_Player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Leash", meta = (ClampMin = "0", Units = "Centimeters"))
	float LeashSignalDistance = 80.f;

	/** Seconds P2, P3 or P4 stays out of the framing before it is sent back to the center. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Recall", meta = (ClampMin = "0.1", Units = "Seconds"))
	float RecallDelay = 3.f;

	/** Center taken: how far in cm around it a free place is searched. Nothing within it: searched up to twice this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Recall", meta = (ClampMin = "0", Units = "Centimeters"))
	float RecallSearchRadius = 600.f;

	/** Sound played when the character disappears and its badge starts to slide. Empty: no sound (warning in the log). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Recall")
	TObjectPtr<USoundBase> RecallStartSound;

	/** Sound played when the character appears at the center. Empty: no sound (warning in the log). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Recall")
	TObjectPtr<USoundBase> RecallEndSound;

	/** Full-screen widget that shows the badges (WBP_HubRecallBadges). Empty: the players come back without a badge (warning in the log). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Recall")
	TSubclassOf<UWB_HubRecallBadges_Base> RecallBadgesClass;

	/** Size of the badge, in UI units (pixels at 1080p). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Recall", meta = (ClampMin = "8"))
	float RecallBadgeSize = 80.f;

	/** Gap between the edge of the image and the badge that waits there, in UI units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hub Camera|Recall", meta = (ClampMin = "0"))
	float RecallBadgeEdgeMargin = 24.f;
};

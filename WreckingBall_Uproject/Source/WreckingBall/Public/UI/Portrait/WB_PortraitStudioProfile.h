#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WB_PortraitStudioProfile.generated.h"

class ACharacter;
class AWB_PortraitStudio_Base;
class UAnimationAsset;

/**
 * Settings of the player portraits (devis ui-match, lot 5c): the 3D busts of the Derby scoreboard, made by a private studio on each machine
 * from the look and the team of the player, never every frame. The camera, the lights and the framing are components of the studio Blueprint.
 * Read by UWB_PortraitSubsystem from Project Settings > Game > Wrecking Ball UI > Portrait Studio (DA_PortraitStudio_Default).
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.UI"))
class WRECKINGBALL_API UWB_PortraitStudioProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Studio spawned on each machine to make the portraits (BP_PortraitStudio): camera, lights and framing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Studio")
	TSubclassOf<AWB_PortraitStudio_Base> StudioClass;

	/** Where the studio is spawned in each map, far from the play area. Its subject is visible only to its camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Studio")
	FVector StudioLocation = FVector(0.0, 0.0, -20000.0);

	/** Character whose default mesh and materials dress the subject of the studio (BP_SoccerPlayer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subject")
	TSubclassOf<ACharacter> CharacterClass;

	/** Material slot of the mesh that receives the team material (the same slot as the character, see ApplyTeamVisuals of BP_SoccerPlayer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subject", meta = (ClampMin = "0"))
	int32 TeamMaterialSlot = 0;

	/** Animation that poses the subject. None: the reference pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subject")
	TObjectPtr<UAnimationAsset> PoseAnimation = nullptr;

	/** Time in PoseAnimation of the frozen pose, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subject", meta = (ClampMin = "0"))
	float PoseTime = 0.f;

	/** Yaw of the subject, in degrees, for a portrait that faces the right of the screen (left team of the Derby, turned toward the center). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subject")
	float FacingRightYaw = -30.f;

	/** Yaw of the subject, in degrees, for a portrait that faces the left of the screen (right team of the Derby). A real turn, not a mirror. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subject")
	float FacingLeftYaw = 30.f;

	/** Kind of the portrait images in the image cache. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Image", meta = (Categories = "Image"))
	FGameplayTag ImageKind;

	/** Size of a portrait image in pixels (square). 256 for a bust shown at 126 px. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Image", meta = (ClampMin = "16", ClampMax = "1024"))
	int32 ImageSize = 256;

	/** Rendering size factor: the studio renders ImageSize x Supersample pixels, then averages them down (smooth edges). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Image", meta = (ClampMin = "1", ClampMax = "4"))
	int32 Supersample = 2;

	/** Seconds before a second capture of a new portrait, once the textures of the subject have streamed in. 0: a single capture. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Image", meta = (ClampMin = "0"))
	float RecaptureDelay = 0.5f;

	/** Raise it after a change of the studio (framing, lights, pose): every portrait of the cache is made again at the next request. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Image")
	int32 StudioVersion = 1;
};

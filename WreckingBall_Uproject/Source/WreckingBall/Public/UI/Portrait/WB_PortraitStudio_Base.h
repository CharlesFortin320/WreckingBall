#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_PortraitStudio_Base.generated.h"

class UAnimationAsset;
class UMaterialInterface;
class USceneCaptureComponent2D;
class USkeletalMesh;
class USkeletalMeshComponent;
class UTextureRenderTarget2D;

/** What the studio must show for one portrait: built by UWB_PortraitSubsystem from the look and the team of a player. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_PortraitSubject
{
	GENERATED_BODY()

	/** Look of the player (pieces). The Blueprint dresses the extra pieces in OnSubjectDressed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portrait")
	FWB_PlayerLook Look;

	/** Team of the player (-1: none). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portrait")
	int32 TeamIndex = -1;

	/** Mesh of the subject. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portrait")
	TObjectPtr<USkeletalMesh> Mesh = nullptr;

	/** Material of each slot of Mesh (team material included). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portrait")
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	/** Animation of the frozen pose. None: reference pose. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portrait")
	TObjectPtr<UAnimationAsset> PoseAnimation = nullptr;

	/** Time of the pose in PoseAnimation, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portrait")
	float PoseTime = 0.f;

	/** Yaw of the subject in degrees (turned toward the center of the screen). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portrait")
	float Yaw = 0.f;
};

/**
 * Private portrait studio of a machine (devis ui-match, lot 5c), on the model of BP_BallPedestal: a subject visible only to the studio camera,
 * lights that light only the subject (lighting channel 2), and a Scene Capture that renders only on demand, never every frame.
 * Spawned by UWB_PortraitSubsystem far from the play area (DA_PortraitStudio_Default). Not replicated: each machine makes its own portraits.
 * The Blueprint child (BP_PortraitStudio) places the camera and adds the lights; its Construction Script can preview a subject.
 * A capture is two passes (final color, then scene color whose alpha is the inverse coverage), averaged down to a straight-alpha image.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API AWB_PortraitStudio_Base : public AActor
{
	GENERATED_BODY()

public:
	AWB_PortraitStudio_Base();

	/** Root of the studio. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portrait")
	TObjectPtr<USceneComponent> Root;

	/** Turns the subject (Yaw of the portrait). Place the subject under it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portrait")
	TObjectPtr<USceneComponent> SubjectPivot;

	/** The dressed and posed character, visible only to the studio camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portrait")
	TObjectPtr<USkeletalMeshComponent> Subject;

	/** Studio camera: place it to frame the bust; its field of view and post process (fixed exposure) are the look of the portraits. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portrait")
	TObjectPtr<USceneCaptureComponent2D> Capture;

	/** Dresses, poses and turns the subject, and turns the studio lights on. Capture on a later frame (the render state must be updated first). */
	UFUNCTION(BlueprintCallable, Category = "Portrait")
	void DressSubject(const FWB_PortraitSubject& InSubject);

	/** Renders the subject into Size x Size straight-alpha pixels (BGRA, top row first), rendered at Size x Supersample. False when the render failed. */
	bool CaptureImage(int32 Size, int32 Supersample, TArray<FColor>& OutPixels);

	/** Turns the studio lights off and hides the subject until the next portrait. */
	UFUNCTION(BlueprintCallable, Category = "Portrait")
	void EndCapture();

protected:
	virtual void BeginPlay() override;

	/** Called after DressSubject: add the pieces of the look here (H7) or adjust the framing. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Portrait")
	void OnSubjectDressed(const FWB_PortraitSubject& InSubject);

	/** Shows or hides the lights of the studio and the subject. */
	void SetStudioActive(bool bActive);

	/** Primitives of the subject: the subject and every mesh attached to it (pieces). */
	TArray<UPrimitiveComponent*> GetSubjectPrimitives() const;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> ColorTarget;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> MaskTarget;
};

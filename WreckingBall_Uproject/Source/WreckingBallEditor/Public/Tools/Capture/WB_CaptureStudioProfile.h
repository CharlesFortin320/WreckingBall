// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "WB_CaptureStudioProfile.generated.h"

/**
 * Capture studio of WB Tools > Content > UI Captures (devis main-menu-hub, lot I): how an object (ball, later a cosmetic piece) is framed, lit
 * and exposed when its icon is captured into a texture. The studio is a private preview scene of the editor, never a map: only the object is
 * rendered, on a transparent background. One profile per kind of icon (DA_CaptureStudio_Ball...).
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Tools"))
class WRECKINGBALLEDITOR_API UWB_CaptureStudioProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ---- Output ----

	/** Width and height of the icon texture in pixels (power of 2, e.g. 256). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Output", meta = (ClampMin = "16", ClampMax = "2048"))
	int32 Resolution = 256;

	// ---- Framing ----

	/** Rotation given to the object before the capture (e.g. a yaw to show the logo of a ball). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Framing")
	FRotator ObjectRotation = FRotator::ZeroRotator;

	/** Camera angle above the object in degrees (0 = side view, 90 = from above). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Framing", meta = (ClampMin = "-89", ClampMax = "89", Units = "Degrees"))
	float CameraPitch = 20.f;

	/** Camera angle around the object in degrees (0 = looking along +X). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Framing", meta = (Units = "Degrees"))
	float CameraYaw = -35.f;

	/** Field of view of the capture camera in degrees. Small values flatten the perspective. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Framing", meta = (ClampMin = "5", ClampMax = "120", Units = "Degrees"))
	float FieldOfView = 30.f;

	/** Empty space around the object, as a fraction of its size (0.1 = 10 % on each side). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Framing", meta = (ClampMin = "0", ClampMax = "2"))
	float FramingMargin = 0.08f;

	// ---- Lighting ----

	/** Direction of the key light (directional light of the studio). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lighting")
	FRotator LightRotation = FRotator(-40.f, -60.f, 0.f);

	/** Intensity of the key light (lux). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lighting", meta = (ClampMin = "0"))
	float LightIntensity = 3.f;

	/** Color of the key light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lighting")
	FLinearColor LightColor = FLinearColor::White;

	/** Intensity of the ambient sky light that fills the shadows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lighting", meta = (ClampMin = "0"))
	float SkyIntensity = 1.f;

	/** Fixed exposure of the capture in EV: +1 doubles the brightness, -1 halves it. No auto exposure, so every icon gets the same light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lighting", meta = (ClampMin = "-10", ClampMax = "10"))
	float ExposureBias = 0.f;
};

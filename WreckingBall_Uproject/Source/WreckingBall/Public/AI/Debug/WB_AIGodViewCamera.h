#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WB_AIGodViewCamera.generated.h"

class UCameraComponent;
class UWB_AIDebugStyleProfile;

/**
 * God View of the AI debug tools (debug-tools devis, lot 3): a top view framed on the Field Layout, turned like the match camera.
 * Spawned and driven by UWB_AIDebugSubsystem (camera God View): orthographic or perspective, zoom and pan, back to the automatic framing.
 * Every setting comes from DA_AIDebugStyle_Default (God View section). Never placed in a map.
 */
UCLASS(NotPlaceable, Transient)
class WRECKINGBALL_API AWB_AIGodViewCamera : public AActor
{
	GENERATED_BODY()

public:
	AWB_AIGodViewCamera();

	/**
	 * Frames FieldBox seen from above, the top of the screen along Yaw (the yaw of the match camera). Resets the zoom and the pan.
	 * @param bOrthographic Orthographic view, else perspective.
	 */
	void Frame(const FBox& FieldBox, float Yaw, const UWB_AIDebugStyleProfile* Style, bool bOrthographic);

	/** Back to the automatic framing (zoom 1, no pan). */
	void ResetFraming();

	/** Orthographic or perspective view, same framing. */
	void SetOrthographic(bool bOrthographic);

	/** True when the view is orthographic. */
	bool IsOrthographic() const { return bOrtho; }

	/** Zooms by Notches mouse wheel notches (positive: closer). */
	void Zoom(float Notches);

	/** Pans by a mouse move in pixels of a viewport ViewportWidth pixels wide. */
	void Pan(const FVector2D& PixelDelta, float ViewportWidth);

private:
	void ApplyView();

	UPROPERTY(VisibleAnywhere, Category = "God View")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TObjectPtr<UWB_AIDebugStyleProfile> Style;

	FVector FieldCenter = FVector::ZeroVector;
	float FieldTop = 0.f;
	float BaseWidth = 1000.f;
	float ViewYaw = 0.f;
	float ZoomFactor = 1.f;
	FVector PanOffset = FVector::ZeroVector;
	bool bOrtho = true;
};

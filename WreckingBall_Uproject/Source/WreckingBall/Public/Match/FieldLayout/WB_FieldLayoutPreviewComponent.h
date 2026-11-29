#pragma once

#include "CoreMinimal.h"
#include "Debug/DebugDrawComponent.h"

#include "WB_FieldLayoutPreviewComponent.generated.h"

/**
 * Preview of AWB_FieldLayout (devis field-layout, lot 2): the three band ribbons with their names, the threshold margin along each
 * boundary, the zone boxes in the color of their team and the neutral space in gray.
 * Hidden in game, unless the debug WB.FieldLayout.Debug is on. Rebuilt when the layout changes (no tick).
 */
UCLASS(ClassGroup = (WreckingBall))
class WRECKINGBALL_API UWB_FieldLayoutPreviewComponent : public UDebugDrawComponent
{
	GENERATED_BODY()

public:
	UWB_FieldLayoutPreviewComponent();

protected:
	virtual FDebugRenderSceneProxy* CreateDebugSceneProxy() override;
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
	virtual FDebugDrawDelegateHelper& GetDebugDrawDelegateHelper() override { return LabelsHelper; }

private:
	/** Draws the band names only while the viewport show flag Field Layout is on. */
	struct FLabelsHelper : public FDebugDrawDelegateHelper
	{
	protected:
		virtual void DrawDebugLabels(UCanvas* Canvas, APlayerController* PlayerController) override;
	};

	FLabelsHelper LabelsHelper;
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ComponentVisualizer.h"

class UWB_CrateProfile;

/**
 * Viewport handles of UWB_CrateProfileComponent (devis remplissage-caisses, lot 1): the floor and rim contours of the crate profile, the walls
 * between them, the diagnostic text. Dragging a handle with the gizmo moves the corner in the shared profile asset (undoable). Handles can be
 * picked in the crate Blueprint editor only: placed crates show the profile without handles. Colors and sizes: Project Settings > Editor >
 * WB Tools > Crate Profile.
 */
class FWB_CrateProfileVisualizer : public FComponentVisualizer
{
public:
	virtual void DrawVisualization(const UActorComponent* Component, const FSceneView* View, FPrimitiveDrawInterface* PDI) override;
	virtual void DrawVisualizationHUD(const UActorComponent* Component, const FViewport* Viewport, const FSceneView* View, FCanvas* Canvas) override;
	virtual bool VisProxyHandleClick(FEditorViewportClient* Client, HComponentVisProxy* Proxy, const FViewportClick& Click) override;
	virtual bool GetWidgetLocation(const FEditorViewportClient* Client, FVector& OutLocation) const override;
	virtual bool HandleInputDelta(FEditorViewportClient* Client, FViewport* Viewport, FVector& Translation, FRotator& Rotation, FVector& Scale) override;
	virtual void TrackingStarted(FEditorViewportClient* Client) override;
	virtual void TrackingStopped(FEditorViewportClient* Client, bool bDidMove) override;
	virtual UActorComponent* GetEditedComponent() const override;
	virtual bool IsVisualizingArchetype() const override;
	virtual void EndEditing() override;

private:
	/** Profile of the edited component, null when none. */
	UWB_CrateProfile* GetEditedProfile() const;

	FComponentPropertyPath Edited;
	int32 CornerIndex = INDEX_NONE;
	bool bRim = false;
	/** Index of the open "Move Corner" transaction, INDEX_NONE when none. */
	int32 TransactionIndex = INDEX_NONE;
};

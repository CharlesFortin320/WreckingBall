// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/CrateProfile/WB_CrateProfileVisualizer.h"

#include "ActorEditorUtils.h"
#include "CanvasItem.h"
#include "Editor.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "SceneManagement.h"
#include "Tools/CrateProfile/WB_CrateProfile.h"
#include "Tools/CrateProfile/WB_CrateProfileComponent.h"
#include "Tools/CrateProfile/WB_CrateProfileLibrary.h"
#include "Tools/WB_ToolsSettings.h"

#define LOCTEXT_NAMESPACE "WBCrateProfileVisualizer"

struct HCrateCornerProxy : public HComponentVisProxy
{
	DECLARE_HIT_PROXY();

	HCrateCornerProxy(const UActorComponent* Component, int32 InCorner, bool bInRim)
		: HComponentVisProxy(Component, HPP_Foreground), Corner(InCorner), bRim(bInRim)
	{
	}

	int32 Corner;
	bool bRim;
};
IMPLEMENT_HIT_PROXY(HCrateCornerProxy, HComponentVisProxy);

namespace WBCrateProfileVisualizer
{
	/** True when the component belongs to the preview actor of a Blueprint editor: the only place where the shared profile is edited. */
	bool IsInBlueprintEditor(const UActorComponent* Component)
	{
		const AActor* Owner = Component ? Component->GetOwner() : nullptr;
		return Owner && FActorEditorUtils::IsAPreviewOrInactiveActor(Owner);
	}
}

void FWB_CrateProfileVisualizer::DrawVisualization(const UActorComponent* Component, const FSceneView*, FPrimitiveDrawInterface* PDI)
{
	const UWB_CrateProfileComponent* ProfileComponent = Cast<UWB_CrateProfileComponent>(Component);
	const UWB_CrateProfile* Profile = ProfileComponent ? ProfileComponent->Profile.Get() : nullptr;
	if (!Profile || Profile->FloorCorners.Num() != 4 || Profile->RimCorners.Num() != 4)
	{
		return;
	}
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	const FTransform& Frame = ProfileComponent->GetComponentTransform();
	const bool bValid = UWB_CrateProfileLibrary::GetProfileDiagnostic(Profile).IsEmpty();
	const bool bPickable = WBCrateProfileVisualizer::IsInBlueprintEditor(Component);
	const bool bEditingThis = Edited.GetComponent() == Component;

	for (const bool bUpper : {false, true})
	{
		const TArray<FVector>& Points = bUpper ? Profile->RimCorners : Profile->FloorCorners;
		const FLinearColor Color = !bValid ? Settings->CrateProfileInvalidColor : (bUpper ? Settings->CrateProfileRimColor : Settings->CrateProfileFloorColor);
		for (int32 I = 0; I < Points.Num(); ++I)
		{
			const FVector Point = Frame.TransformPosition(Points[I]);
			PDI->DrawLine(Point, Frame.TransformPosition(Points[(I + 1) % Points.Num()]), Color, SDPG_Foreground, Settings->CrateProfileLineThickness);
			if (bUpper)
			{
				// Wall edge from the rim corner down to its floor corner.
				PDI->DrawLine(Point, Frame.TransformPosition(Profile->FloorCorners[I]), Color, SDPG_Foreground, Settings->CrateProfileLineThickness);
			}
			const bool bSelected = bEditingThis && CornerIndex == I && bRim == bUpper;
			if (bPickable)
			{
				PDI->SetHitProxy(new HCrateCornerProxy(Component, I, bUpper));
			}
			PDI->DrawPoint(Point, bSelected ? Settings->CrateProfileSelectedColor : Color, Settings->CrateProfileHandleSize, SDPG_Foreground);
			if (bPickable)
			{
				PDI->SetHitProxy(nullptr);
			}
		}
	}
}

void FWB_CrateProfileVisualizer::DrawVisualizationHUD(const UActorComponent* Component, const FViewport*, const FSceneView*, FCanvas* Canvas)
{
	const UWB_CrateProfileComponent* ProfileComponent = Cast<UWB_CrateProfileComponent>(Component);
	if (!ProfileComponent || !Canvas)
	{
		return;
	}
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	const FString Error = UWB_CrateProfileLibrary::GetProfileDiagnostic(ProfileComponent->Profile);
	if (!Error.IsEmpty())
	{
		FCanvasTextItem Item(Settings->CrateProfileDiagnosticPosition, FText::FromString(TEXT("Crate Profile: ") + Error), GEngine->GetSmallFont(),
			Settings->CrateProfileInvalidColor);
		Item.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(Item);
	}
}

bool FWB_CrateProfileVisualizer::VisProxyHandleClick(FEditorViewportClient*, HComponentVisProxy* Proxy, const FViewportClick&)
{
	if (!Proxy || !Proxy->IsA(HCrateCornerProxy::StaticGetType()))
	{
		return false;
	}
	const HCrateCornerProxy* Hit = static_cast<HCrateCornerProxy*>(Proxy);
	const UActorComponent* Component = Hit->Component.Get();
	if (!WBCrateProfileVisualizer::IsInBlueprintEditor(Component))
	{
		return false;
	}
	Edited = FComponentPropertyPath(Component);
	CornerIndex = Hit->Corner;
	bRim = Hit->bRim;
	return Edited.IsValid();
}

UActorComponent* FWB_CrateProfileVisualizer::GetEditedComponent() const
{
	return Edited.GetComponent();
}

UWB_CrateProfile* FWB_CrateProfileVisualizer::GetEditedProfile() const
{
	const UWB_CrateProfileComponent* Component = Cast<UWB_CrateProfileComponent>(GetEditedComponent());
	return Component ? Component->Profile.Get() : nullptr;
}

bool FWB_CrateProfileVisualizer::IsVisualizingArchetype() const
{
	const AActor* Owner = Edited.GetParentOwningActor();
	return Owner && FActorEditorUtils::IsAPreviewOrInactiveActor(Owner);
}

bool FWB_CrateProfileVisualizer::GetWidgetLocation(const FEditorViewportClient*, FVector& OutLocation) const
{
	const UWB_CrateProfileComponent* Component = Cast<UWB_CrateProfileComponent>(GetEditedComponent());
	const UWB_CrateProfile* Profile = GetEditedProfile();
	if (!Component || !Profile)
	{
		return false;
	}
	const TArray<FVector>& Points = bRim ? Profile->RimCorners : Profile->FloorCorners;
	if (!Points.IsValidIndex(CornerIndex))
	{
		return false;
	}
	OutLocation = Component->GetComponentTransform().TransformPosition(Points[CornerIndex]);
	return true;
}

bool FWB_CrateProfileVisualizer::HandleInputDelta(FEditorViewportClient*, FViewport*, FVector& Translation, FRotator&, FVector&)
{
	const UWB_CrateProfileComponent* Component = Cast<UWB_CrateProfileComponent>(GetEditedComponent());
	UWB_CrateProfile* Profile = GetEditedProfile();
	if (!Component || !Profile || Translation.IsZero())
	{
		return false;
	}
	TArray<FVector>& Points = bRim ? Profile->RimCorners : Profile->FloorCorners;
	if (!Points.IsValidIndex(CornerIndex))
	{
		return false;
	}
	// The corner lives in the shared profile asset: every crate of the model follows.
	Profile->Modify();
	Points[CornerIndex] += Component->GetComponentTransform().InverseTransformVector(Translation);
	Profile->PostEditChange();
	return true;
}

void FWB_CrateProfileVisualizer::TrackingStarted(FEditorViewportClient*)
{
	if (GEditor && GetEditedProfile() && CornerIndex != INDEX_NONE && TransactionIndex == INDEX_NONE)
	{
		TransactionIndex = GEditor->BeginTransaction(LOCTEXT("MoveCorner", "WB Tools: Crate Profile - Move Corner"));
	}
}

void FWB_CrateProfileVisualizer::TrackingStopped(FEditorViewportClient*, bool)
{
	if (GEditor && TransactionIndex != INDEX_NONE)
	{
		GEditor->EndTransaction();
	}
	TransactionIndex = INDEX_NONE;
}

void FWB_CrateProfileVisualizer::EndEditing()
{
	if (GEditor && TransactionIndex != INDEX_NONE)
	{
		GEditor->EndTransaction();
	}
	TransactionIndex = INDEX_NONE;
	Edited.Reset();
	CornerIndex = INDEX_NONE;
}

#undef LOCTEXT_NAMESPACE

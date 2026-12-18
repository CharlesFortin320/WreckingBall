#include "Match/FieldLayout/WB_FieldLayoutPreviewComponent.h"

#include "Components/SplineComponent.h"
#include "DebugRenderSceneProxy.h"
#include "DynamicMeshBuilder.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Match/FieldLayout/WB_FieldLayout.h"
#include "Match/FieldLayout/WB_FieldLayoutProfile.h"
#include "Match/WB_TeamDefinitionData.h"
#include "Match/WB_TeamLibrary.h"
#include "Match/WB_TeamZoneComponent.h"
#include "SceneView.h"

#define LOCTEXT_NAMESPACE "WBFieldLayoutPreview"

namespace WBFieldLayoutPreview
{
	/** Viewport Show menu > Field Layout: shows or hides the field layout preview (editor viewports and Play). Never drawn in Shipping. */
	static TCustomShowFlag<EShowFlagShippingValue::ForceDisabled> ShowFieldLayout(TEXT("FieldLayout"), true, SFG_Normal, LOCTEXT("ShowFieldLayout", "Field Layout"));
	/** Spacing in cm of the ribbon samples along the field (technical: smoothness of the ribbons). */
	constexpr double SampleSpacing = 50.0;
	constexpr int32 MaxSamples = 400;
	/** Small height steps in cm between the layers, so they do not z-fight (technical). */
	constexpr double LayerStep = 1.0;

	class FProxy final : public FDebugRenderSceneProxy
	{
	public:
		explicit FProxy(const UPrimitiveComponent* InComponent, bool bGameWorld)
			: FDebugRenderSceneProxy(InComponent)
		{
			// Editor viewports draw the "Editor" show flag, game viewports (PIE) the "Game" one.
			ViewFlagName = bGameWorld ? TEXT("Game") : TEXT("Editor");
			ViewFlagIndex = uint32(FEngineShowFlags::FindIndexByName(*ViewFlagName));
			DrawType = SolidAndWireMeshes;
		}

		virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
		{
			const bool bShown = IsShown(View) && View->Family->EngineShowFlags.GetSingleFlag(ViewFlagIndex) && ShowFieldLayout.IsEnabled(View->Family->EngineShowFlags);
			FPrimitiveViewRelevance Result;
			Result.bDrawRelevance = bShown;
			Result.bDynamicRelevance = true;
			Result.bNormalTranslucency = bShown;
			Result.bSeparateTranslucency = bShown;
			return Result;
		}

		virtual uint32 GetMemoryFootprint() const override { return sizeof(*this) + GetAllocatedSize(); }
	};

	/** Adds a flat strip between two field curves (Low, High at each Along sample) as a two-sided mesh. */
	void AddRibbon(FDebugRenderSceneProxy& Proxy, const AWB_FieldLayout& Layout, double AlongMin, double AlongMax, double Z, const FLinearColor& Color,
		TFunctionRef<bool(double, double&, double&)> GetRange)
	{
		if (AlongMax <= AlongMin || Color.A <= 0.f)
		{
			return;
		}
		const int32 Steps = FMath::Clamp(FMath::CeilToInt((AlongMax - AlongMin) / SampleSpacing), 1, MaxSamples);
		FDebugRenderSceneProxy::FMesh Mesh;
		for (int32 i = 0; i <= Steps; ++i)
		{
			const double Along = FMath::Lerp(AlongMin, AlongMax, static_cast<double>(i) / Steps);
			double Low = 0.0, High = 0.0;
			if (!GetRange(Along, Low, High))
			{
				return;
			}
			High = FMath::Max(High, Low);
			const FVector A = Layout.FromField(FVector2D(Along, Low), Z);
			const FVector B = Layout.FromField(FVector2D(Along, High), Z);
			Mesh.Vertices.Add(FDynamicMeshVertex(FVector3f(A)));
			Mesh.Vertices.Add(FDynamicMeshVertex(FVector3f(B)));
			Mesh.Box += A;
			Mesh.Box += B;
		}
		for (int32 i = 0; i < Steps; ++i)
		{
			const uint32 V = i * 2;
			// Both windings: visible from above and below.
			Mesh.Indices.Append({ V, V + 1, V + 2, V + 1, V + 3, V + 2 });
			Mesh.Indices.Append({ V, V + 2, V + 1, V + 1, V + 2, V + 3 });
		}
		Mesh.Color = Color.ToFColor(true);
		Proxy.Meshes.Add(MoveTemp(Mesh));
	}

	FLinearColor GetTeamColor(const UObject* WorldContextObject, int32 TeamIndex, const FLinearColor& Fallback)
	{
		FWB_TeamDefinition Definition;
		return TeamIndex >= 0 && UWB_TeamLibrary::GetTeamDefinition(WorldContextObject, TeamIndex, Definition) ? Definition.RingColor : Fallback;
	}
}

void UWB_FieldLayoutPreviewComponent::FLabelsHelper::DrawDebugLabels(UCanvas* Canvas, APlayerController* PlayerController)
{
	if (Canvas && Canvas->SceneView && Canvas->SceneView->Family && !WBFieldLayoutPreview::ShowFieldLayout.IsEnabled(Canvas->SceneView->Family->EngineShowFlags))
	{
		return;
	}
	FDebugDrawDelegateHelper::DrawDebugLabels(Canvas, PlayerController);
}

UWB_FieldLayoutPreviewComponent::UWB_FieldLayoutPreviewComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	CastShadow = false;
	bHiddenInGame = true;
	bIsEditorOnly = false;
}

FDebugRenderSceneProxy* UWB_FieldLayoutPreviewComponent::CreateDebugSceneProxy()
{
	using namespace WBFieldLayoutPreview;

	const AWB_FieldLayout* Layout = Cast<AWB_FieldLayout>(GetOwner());
	const UWB_FieldLayoutProfile* Profile = Layout ? Layout->Profile.Get() : nullptr;
	if (!Layout || !Profile)
	{
		return nullptr;
	}
	const UWorld* World = GetWorld();
	FProxy* Proxy = new FProxy(this, World && World->IsGameWorld());

	double FieldMin = 0.0, FieldMax = 0.0;
	if (!Layout->GetFieldAlongRange(FieldMin, FieldMax))
	{
		return Proxy;
	}
	const double Z = Layout->GetActorLocation().Z + Profile->PreviewHeight;
	const double Margin = Profile->BandThresholdMargin;

	auto Boundary = [Layout](bool bUpper, double Along, double& OutY) { return Layout->GetBoundaryAt(bUpper, Along, OutY); };
	auto Edges = [Layout](double Along, double& OutUpper, double& OutLower) { return Layout->GetFieldEdgesAt(Along, OutUpper, OutLower); };

	// Bands.
	AddRibbon(*Proxy, *Layout, FieldMin, FieldMax, Z, Profile->UpperBandColor, [&](double Along, double& Low, double& High)
	{
		double Lower = 0.0;
		return Boundary(true, Along, Low) && Edges(Along, High, Lower);
	});
	AddRibbon(*Proxy, *Layout, FieldMin, FieldMax, Z, Profile->CenterBandColor, [&](double Along, double& Low, double& High)
	{
		return Boundary(false, Along, Low) && Boundary(true, Along, High);
	});
	AddRibbon(*Proxy, *Layout, FieldMin, FieldMax, Z, Profile->LowerBandColor, [&](double Along, double& Low, double& High)
	{
		double Upper = 0.0;
		return Edges(Along, Upper, Low) && Boundary(false, Along, High);
	});

	// Threshold margins along each boundary.
	for (const bool bUpper : { true, false })
	{
		AddRibbon(*Proxy, *Layout, FieldMin, FieldMax, Z + LayerStep, Profile->MarginColor, [&](double Along, double& Low, double& High)
		{
			double Y = 0.0;
			if (!Boundary(bUpper, Along, Y))
			{
				return false;
			}
			Low = Y - Margin;
			High = Y + Margin;
			return true;
		});
		FLinearColor LineColor = Profile->MarginColor;
		LineColor.A = 1.f;
		const TArray<FVector2D>& Points = Layout->GetBoundaryPoints(bUpper);
		for (int32 i = 0; i + 1 < Points.Num(); ++i)
		{
			Proxy->Lines.Add(FDebugRenderSceneProxy::FDebugLine(Layout->FromField(Points[i], Z + 2 * LayerStep), Layout->FromField(Points[i + 1], Z + 2 * LayerStep),
				LineColor.ToFColor(true), Profile->PreviewLineThickness));
		}
	}

	// Zones, in the color of their team, and the neutral space between them.
	FVector2D AlongRanges[2], AcrossRanges[2];
	const UWB_TeamZoneComponent* Zones[2] = { Layout->ZoneSideA.Get(), Layout->ZoneSideB.Get() };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (!Zones[Index])
		{
			continue;
		}
		Layout->GetZoneFieldRect(Zones[Index], AlongRanges[Index], AcrossRanges[Index]);
		const FLinearColor TeamColor = GetTeamColor(Layout, Zones[Index]->TeamIndex, Profile->NeutralColor);
		FLinearColor Fill = TeamColor;
		Fill.A = Profile->ZoneFillOpacity;
		const FVector2D AcrossRange = AcrossRanges[Index];
		AddRibbon(*Proxy, *Layout, AlongRanges[Index].X, AlongRanges[Index].Y, Z + 3 * LayerStep, Fill, [AcrossRange](double, double& Low, double& High)
		{
			Low = AcrossRange.X;
			High = AcrossRange.Y;
			return true;
		});
		const double OutlineZ = Z + 4 * LayerStep;
		const FVector Corners[4] = {
			Layout->FromField(FVector2D(AlongRanges[Index].X, AcrossRanges[Index].X), OutlineZ),
			Layout->FromField(FVector2D(AlongRanges[Index].Y, AcrossRanges[Index].X), OutlineZ),
			Layout->FromField(FVector2D(AlongRanges[Index].Y, AcrossRanges[Index].Y), OutlineZ),
			Layout->FromField(FVector2D(AlongRanges[Index].X, AcrossRanges[Index].Y), OutlineZ) };
		FLinearColor Outline = TeamColor;
		Outline.A = 1.f;
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			Proxy->Lines.Add(FDebugRenderSceneProxy::FDebugLine(Corners[Corner], Corners[(Corner + 1) % 4], Outline.ToFColor(true), Profile->PreviewLineThickness));
		}
	}
	double GapMin = 0.0, GapMax = 0.0;
	if (Zones[0] && Zones[1])
	{
		const int32 First = AlongRanges[0].X <= AlongRanges[1].X ? 0 : 1;
		GapMin = AlongRanges[First].Y;
		GapMax = AlongRanges[1 - First].X;
		AddRibbon(*Proxy, *Layout, GapMin, GapMax, Z + 3 * LayerStep, Profile->NeutralColor, [&](double Along, double& Low, double& High)
		{
			return Edges(Along, High, Low);
		});
	}

	// Names of the bands (middle of the field) and of the neutral space.
	const double MidAlong = GapMax > GapMin ? 0.5 * (GapMin + GapMax) : 0.5 * (FieldMin + FieldMax);
	const double LabelZ = Z + 5 * LayerStep;
	double UpperY = 0.0, LowerY = 0.0, UpperEdge = 0.0, LowerEdge = 0.0;
	if (Boundary(true, MidAlong, UpperY) && Boundary(false, MidAlong, LowerY) && Edges(MidAlong, UpperEdge, LowerEdge))
	{
		const double LabelAlong = 0.5 * (FieldMin + MidAlong);
		Proxy->Texts.Add(FDebugRenderSceneProxy::FText3d(Profile->UpperBandLabel, Layout->FromField(FVector2D(LabelAlong, 0.5 * (UpperY + UpperEdge)), LabelZ), Profile->LabelColor));
		Proxy->Texts.Add(FDebugRenderSceneProxy::FText3d(Profile->CenterBandLabel, Layout->FromField(FVector2D(LabelAlong, 0.5 * (UpperY + LowerY)), LabelZ), Profile->LabelColor));
		Proxy->Texts.Add(FDebugRenderSceneProxy::FText3d(Profile->LowerBandLabel, Layout->FromField(FVector2D(LabelAlong, 0.5 * (LowerY + LowerEdge)), LabelZ), Profile->LabelColor));
		if (GapMax > GapMin)
		{
			Proxy->Texts.Add(FDebugRenderSceneProxy::FText3d(Profile->NeutralZoneLabel, Layout->FromField(FVector2D(MidAlong, 0.5 * (UpperY + LowerY)), LabelZ), Profile->LabelColor));
		}
	}
	return Proxy;
}

FBoxSphereBounds UWB_FieldLayoutPreviewComponent::CalcBounds(const FTransform& LocalToWorld) const
{
	FBox Box(ForceInit);
	if (const AWB_FieldLayout* Layout = Cast<AWB_FieldLayout>(GetOwner()))
	{
		for (const UPrimitiveComponent* Component : { static_cast<const UPrimitiveComponent*>(Layout->ZoneSideA.Get()), static_cast<const UPrimitiveComponent*>(Layout->ZoneSideB.Get()),
			static_cast<const UPrimitiveComponent*>(Layout->UpperBoundary.Get()), static_cast<const UPrimitiveComponent*>(Layout->LowerBoundary.Get()) })
		{
			if (Component)
			{
				Box += Component->CalcBounds(Component->GetComponentTransform()).GetBox();
			}
		}
	}
	if (!Box.IsValid)
	{
		Box = FBox(LocalToWorld.GetLocation() - FVector(100.0), LocalToWorld.GetLocation() + FVector(100.0));
	}
	return FBoxSphereBounds(Box.ExpandBy(100.0));
}

#undef LOCTEXT_NAMESPACE

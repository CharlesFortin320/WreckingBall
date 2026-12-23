// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/CrateFill/WB_CrateFillLibrary.h"

#include "BlueprintEditor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LineBatchComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Impact/Profile/WB_PhysicsProfile.h"
#include "Misc/ScopeExit.h"
#include "PhysicsEngine/BodySetup.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tools/CrateFill/WB_CrateFillRecipe.h"
#include "Tools/CrateFill/WB_CrateFillSettings.h"
#include "Tools/CrateProfile/WB_CrateProfile.h"
#include "Tools/CrateProfile/WB_CrateProfileComponent.h"
#include "Tools/CrateProfile/WB_CrateProfileLibrary.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsSettings.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "WBCrateFill"

namespace WBCrateFill
{
	/** Tag of every transient component of a preview, so a new preview or Clear removes exactly them. */
	const FName PreviewTag(TEXT("WBCrateFillPreview"));
	constexpr EObjectFlags PreviewFlags = RF_Transient | RF_DuplicateTransient | RF_TextExportTransient;

	/** What the generator needs to know about one product class. */
	struct FProduct
	{
		TSubclassOf<AActor> Class;
		UStaticMesh* Mesh = nullptr;
		TArray<TObjectPtr<UMaterialInterface>> Materials;
		/** Mesh in the actor frame (Blueprint offset and scale). */
		FTransform MeshToActor;
		/** Points of the simple collision (or of the mesh bounds when it has none), in the actor frame: their hull is the product volume. */
		TArray<FVector> Points;
		bool bHasSimpleCollision = false;
		/** Mean half size of the product (cm). */
		double HalfSize = 0.0;
		/** Center of the product volume in the actor frame: the pivot of a product is often at its base. */
		FVector Center = FVector::ZeroVector;
		float Weight = 0.f;
	};

	/** Last report of each crate whose preview is shown. */
	TMap<TWeakObjectPtr<AActor>, FWB_CrateFillReport>& LastReports()
	{
		static TMap<TWeakObjectPtr<AActor>, FWB_CrateFillReport> Reports;
		return Reports;
	}

	/** Static mesh component of a product class: native components first, then the Blueprint components with the overrides of the class. */
	const UStaticMeshComponent* FindProductMesh(UClass* Class, FTransform& OutMeshToActor)
	{
		OutMeshToActor = FTransform::Identity;
		const AActor* Defaults = Class->GetDefaultObject<AActor>();
		TInlineComponentArray<UStaticMeshComponent*> Natives;
		Defaults->GetComponents(Natives);
		for (const UStaticMeshComponent* Mesh : Natives)
		{
			if (Mesh->GetStaticMesh())
			{
				OutMeshToActor = Mesh == Defaults->GetRootComponent() ? FTransform(Mesh->GetRelativeScale3D()) : Mesh->GetRelativeTransform();
				return Mesh;
			}
		}

		UBlueprintGeneratedClass* Generated = Cast<UBlueprintGeneratedClass>(Class);
		TArray<const UBlueprintGeneratedClass*> Hierarchy;
		UBlueprintGeneratedClass::GetGeneratedClassesHierarchy(Class, Hierarchy);
		for (const UBlueprintGeneratedClass* Level : Hierarchy)
		{
			const USimpleConstructionScript* SCS = Level->SimpleConstructionScript;
			if (!SCS || !Generated)
			{
				continue;
			}
			for (USCS_Node* Node : SCS->GetAllNodes())
			{
				const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Node->GetActualComponentTemplate(Generated));
				if (Mesh && Mesh->GetStaticMesh())
				{
					// The root component takes the actor transform (only its scale stays); a child keeps its offset under the root.
					const bool bRoot = SCS->GetRootNodes().Contains(Node) && Node->ParentComponentOrVariableName.IsNone();
					OutMeshToActor = bRoot ? FTransform(Mesh->GetRelativeScale3D()) : Mesh->GetRelativeTransform();
					return Mesh;
				}
			}
		}
		return nullptr;
	}

	/** Physics profile of a product class: the first physics profile property set on its defaults. */
	const UWB_PhysicsProfile* FindPhysicsProfile(UClass* Class)
	{
		const UObject* Defaults = Class->GetDefaultObject();
		for (TFieldIterator<FObjectPropertyBase> It(Class); It; ++It)
		{
			if (It->PropertyClass && It->PropertyClass->IsChildOf(UWB_PhysicsProfile::StaticClass()))
			{
				if (const UWB_PhysicsProfile* Profile = Cast<UWB_PhysicsProfile>(It->GetObjectPropertyValue_InContainer(Defaults)))
				{
					return Profile;
				}
			}
		}
		return nullptr;
	}

	void AddBoxCorners(const FBox& Box, TArray<FVector>& Out)
	{
		for (int32 I = 0; I < 8; ++I)
		{
			Out.Add(FVector(I & 1 ? Box.Max.X : Box.Min.X, I & 2 ? Box.Max.Y : Box.Min.Y, I & 4 ? Box.Max.Z : Box.Min.Z));
		}
	}

	/** Points of the simple collision of a mesh, in the mesh frame. Box, sphere and capsule shapes give the corners of their bounds. */
	bool GetCollisionPoints(const UStaticMesh* Mesh, TArray<FVector>& Out)
	{
		const UBodySetup* Body = Mesh->GetBodySetup();
		if (!Body || Body->AggGeom.GetElementCount() == 0 || Body->GetCollisionTraceFlag() == CTF_UseComplexAsSimple)
		{
			return false;
		}
		for (const FKConvexElem& Convex : Body->AggGeom.ConvexElems)
		{
			const FTransform Transform = Convex.GetTransform();
			for (const FVector& Vertex : Convex.VertexData)
			{
				Out.Add(Transform.TransformPosition(Vertex));
			}
		}
		for (const FKBoxElem& Box : Body->AggGeom.BoxElems)
		{
			AddBoxCorners(Box.CalcAABB(FTransform::Identity, 1.f), Out);
		}
		for (const FKSphereElem& Sphere : Body->AggGeom.SphereElems)
		{
			AddBoxCorners(Sphere.CalcAABB(FTransform::Identity, 1.f), Out);
		}
		for (const FKSphylElem& Capsule : Body->AggGeom.SphylElems)
		{
			AddBoxCorners(Capsule.CalcAABB(FTransform::Identity, 1.f), Out);
		}
		return !Out.IsEmpty();
	}

	/**
	 * Reads the products of a recipe list. Entries with a zero weight are left out. Error (with the correction) when a product cannot be used:
	 * no class, physics profile outside the allowed list, no static mesh, or no simple collision when bNeedCollision (free physics objects).
	 */
	FString ReadProducts(const TArray<FWB_CrateFillEntry>& Entries, const TCHAR* ListName, bool bNeedCollision, TArray<FProduct>& Out)
	{
		const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
		if (Settings->CrateFillAllowedPhysicsProfiles.IsEmpty())
		{
			UE_LOG(LogWBTools, Warning, TEXT("[Crate Profile] Allowed Physics Profiles is empty in Project Settings > Editor > WB Tools > Crate Fill."));
			return TEXT("set Allowed Physics Profiles in Project Settings > Editor > WB Tools > Crate Fill.");
		}
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			const FWB_CrateFillEntry& Entry = Entries[Index];
			if (Entry.Weight <= 0.f)
			{
				continue;
			}
			UClass* Class = Entry.Product.Get();
			if (!Class)
			{
				return FString::Printf(TEXT("%s %d has no product: pick a BP_PO class or set its weight to 0."), ListName, Index + 1);
			}
			const UWB_PhysicsProfile* Physics = FindPhysicsProfile(Class);
			const bool bAllowed = Physics && Settings->CrateFillAllowedPhysicsProfiles.ContainsByPredicate(
				[Physics](const TSoftObjectPtr<UWB_PhysicsProfile>& Allowed) { return Allowed.ToSoftObjectPath() == FSoftObjectPath(Physics); });
			if (!bAllowed)
			{
				return FString::Printf(TEXT("%s: %s uses physics profile %s, not allowed in a crate (Project Settings > Editor > WB Tools > Crate Fill)."),
					ListName, *Class->GetName(), Physics ? *Physics->GetName() : TEXT("None"));
			}
			FProduct Product;
			Product.Class = Class;
			Product.Weight = Entry.Weight;
			const UStaticMeshComponent* Mesh = FindProductMesh(Class, Product.MeshToActor);
			if (!Mesh)
			{
				return FString::Printf(TEXT("%s: %s has no static mesh to show: give it one, or remove it from the recipe."), ListName, *Class->GetName());
			}
			Product.Mesh = Mesh->GetStaticMesh();
			Product.Materials = Mesh->OverrideMaterials;
			TArray<FVector> MeshPoints;
			Product.bHasSimpleCollision = GetCollisionPoints(Product.Mesh, MeshPoints);
			if (!Product.bHasSimpleCollision)
			{
				if (bNeedCollision)
				{
					return FString::Printf(TEXT("%s: the mesh %s of %s has no simple collision: add one (the free objects are physics objects)."),
						ListName, *Product.Mesh->GetName(), *Class->GetName());
				}
				AddBoxCorners(Product.Mesh->GetBoundingBox(), MeshPoints);
			}
			FBox Box(ForceInit);
			for (const FVector& Point : MeshPoints)
			{
				Product.Points.Add(Product.MeshToActor.TransformPosition(Point));
				Box += Product.Points.Last();
			}
			Product.HalfSize = (Box.GetExtent().X + Box.GetExtent().Y + Box.GetExtent().Z) / 3.0;
			Product.Center = Box.GetCenter();
			if (Product.HalfSize <= UE_KINDA_SMALL_NUMBER)
			{
				return FString::Printf(TEXT("%s: %s has no size."), ListName, *Class->GetName());
			}
			Out.Add(MoveTemp(Product));
		}
		return FString();
	}

	const FProduct& PickProduct(const TArray<FProduct>& Products, FRandomStream& Stream)
	{
		double Total = 0.0;
		for (const FProduct& Product : Products)
		{
			Total += Product.Weight;
		}
		double Draw = Stream.FRand() * Total;
		for (const FProduct& Product : Products)
		{
			Draw -= Product.Weight;
			if (Draw <= 0.0)
			{
				return Product;
			}
		}
		return Products.Last();
	}

	/** Plane of the allowed volume: a point is inside when Dot(Normal, Point) <= Distance. Normal points out. */
	struct FHalfSpace
	{
		FVector Normal;
		double Distance;
		double Signed(const FVector& Point) const { return FVector::DotProduct(Normal, Point) - Distance; }
	};

	/**
	 * Allowed volume of a crate profile, in the frame of the crate profile component: the hull of the eight corners (walls moved in by the
	 * wall margin), the footprint of the opening above the rim, and the maximum fill height measured from the floor along its normal.
	 */
	struct FVolume
	{
		FVector Origin;
		FVector X;
		FVector Y;
		FVector Up;
		FQuat Frame;
		TArray<FHalfSpace> Walls;
		TArray<FHalfSpace> Floors;
		TArray<FHalfSpace> Opening;
		FVector RimCenter;
		FVector RimNormal;
		TArray<FVector> FloorCorners;
		TArray<FVector> RimCorners;
		double MaxHeight = 0.0;
		double Tolerance = 0.0;

		double Height(const FVector& Point) const { return FVector::DotProduct(Point - Origin, Up); }
	};

	FVector Centroid(const TArray<FVector>& Points)
	{
		FVector Sum = FVector::ZeroVector;
		for (const FVector& Point : Points)
		{
			Sum += Point;
		}
		return Sum / FMath::Max(1, Points.Num());
	}

	FVector AreaNormal(const TArray<FVector>& Points)
	{
		const FVector Center = Centroid(Points);
		FVector Normal = FVector::ZeroVector;
		for (int32 I = 0; I < Points.Num(); ++I)
		{
			Normal += FVector::CrossProduct(Points[I] - Center, Points[(I + 1) % Points.Num()] - Center);
		}
		return Normal.GetSafeNormal();
	}

	FVolume BuildVolume(const UWB_CrateProfile* Profile, double ContactTolerance)
	{
		FVolume Volume;
		Volume.FloorCorners = Profile->FloorCorners;
		Volume.RimCorners = Profile->RimCorners;
		Volume.Tolerance = ContactTolerance;
		Volume.MaxHeight = Profile->MaxFillHeight;
		Volume.Origin = Centroid(Volume.FloorCorners);
		Volume.RimCenter = Centroid(Volume.RimCorners);
		Volume.Up = AreaNormal(Volume.FloorCorners);
		if (FVector::DotProduct(Volume.Up, Volume.RimCenter - Volume.Origin) < 0.0)
		{
			Volume.Up = -Volume.Up;
		}
		Volume.RimNormal = AreaNormal(Volume.RimCorners);
		if (FVector::DotProduct(Volume.RimNormal, Volume.Up) < 0.0)
		{
			Volume.RimNormal = -Volume.RimNormal;
		}
		const FVector Edge = Volume.FloorCorners[1] - Volume.FloorCorners[0];
		Volume.X = (Edge - FVector::DotProduct(Edge, Volume.Up) * Volume.Up).GetSafeNormal();
		Volume.Y = FVector::CrossProduct(Volume.Up, Volume.X);
		Volume.Frame = FRotationMatrix::MakeFromXZ(Volume.X, Volume.Up).ToQuat();

		// Hull of the eight corners: every plane through three corners with all the others behind it.
		TArray<FVector> Corners = Volume.FloorCorners;
		Corners.Append(Volume.RimCorners);
		FBox Box(Corners);
		const double Epsilon = Box.GetSize().Size() * 1e-3;
		for (int32 A = 0; A < Corners.Num(); ++A)
		{
			for (int32 B = A + 1; B < Corners.Num(); ++B)
			{
				for (int32 C = B + 1; C < Corners.Num(); ++C)
				{
					FVector Normal = FVector::CrossProduct(Corners[B] - Corners[A], Corners[C] - Corners[A]);
					if (Normal.Size() <= Epsilon * Epsilon)
					{
						continue;
					}
					Normal.Normalize();
					double Distance = FVector::DotProduct(Normal, Corners[A]);
					double MinSide = 0.0;
					double MaxSide = 0.0;
					for (const FVector& Corner : Corners)
					{
						const double Side = FVector::DotProduct(Normal, Corner) - Distance;
						MinSide = FMath::Min(MinSide, Side);
						MaxSide = FMath::Max(MaxSide, Side);
					}
					if (MaxSide > Epsilon && MinSide < -Epsilon)
					{
						continue;
					}
					if (MaxSide > Epsilon)
					{
						Normal = -Normal;
						Distance = -Distance;
					}
					const double Facing = FVector::DotProduct(Normal, Volume.Up);
					if (Facing > 0.5)
					{
						continue; // The rim cap: the fill may rise above the rim, up to the maximum fill height.
					}
					TArray<FHalfSpace>& Planes = Facing < -0.5 ? Volume.Floors : Volume.Walls;
					const double Margin = Facing < -0.5 ? 0.0 : Profile->WallMargin;
					const bool bKnown = Planes.ContainsByPredicate([&](const FHalfSpace& Plane)
					{
						return FVector::DotProduct(Plane.Normal, Normal) > 0.9999 && FMath::Abs(Plane.Distance + Margin - Distance) < Epsilon;
					});
					if (!bKnown)
					{
						Planes.Add({Normal, Distance - Margin});
					}
				}
			}
		}

		// Above the rim the fill keeps the footprint of the opening, minus the wall margin.
		for (int32 I = 0; I < 4; ++I)
		{
			FVector Along = Volume.RimCorners[(I + 1) % 4] - Volume.RimCorners[I];
			Along -= FVector::DotProduct(Along, Volume.Up) * Volume.Up;
			const FVector Outward = -FVector::CrossProduct(Volume.Up, Along).GetSafeNormal();
			Volume.Opening.Add({Outward, FVector::DotProduct(Outward, Volume.RimCorners[I]) - Profile->WallMargin});
		}
		return Volume;
	}

	/**
	 * Worst way the points get out of the volume under a height cap: the depth (cm, 0 when inside) and the direction that brings the object
	 * back. bOutCap is set when the worst violation is the height cap.
	 */
	double GetViolation(const FVolume& Volume, const TArray<FVector>& Points, double Cap, FVector& OutPush, bool& bOutCap)
	{
		double Worst = 0.0;
		bOutCap = false;
		auto Check = [&](const FHalfSpace& Plane, const FVector& Point)
		{
			const double Depth = Plane.Signed(Point) + Volume.Tolerance;
			if (Depth > Worst)
			{
				Worst = Depth;
				OutPush = -Plane.Normal;
				bOutCap = false;
			}
		};
		for (const FVector& Point : Points)
		{
			for (const FHalfSpace& Plane : Volume.Walls)
			{
				Check(Plane, Point);
			}
			for (const FHalfSpace& Plane : Volume.Floors)
			{
				Check(Plane, Point);
			}
			if (FVector::DotProduct(Point - Volume.RimCenter, Volume.RimNormal) > 0.0)
			{
				for (const FHalfSpace& Plane : Volume.Opening)
				{
					Check(Plane, Point);
				}
			}
			const double Above = Volume.Height(Point) - (Cap - Volume.Tolerance);
			if (Above > Worst)
			{
				Worst = Above;
				OutPush = -Volume.Up;
				bOutCap = true;
			}
		}
		return Worst;
	}

	void TransformPoints(const FProduct& Product, const FTransform& ActorTransform, TArray<FVector>& Out)
	{
		Out.Reset(Product.Points.Num());
		for (const FVector& Point : Product.Points)
		{
			Out.Add(ActorTransform.TransformPosition(Point));
		}
	}

	/** Pushes an object back inside the walls and above the floor, a few times. False when it still does not fit or hits the height cap. */
	bool FitInside(const FVolume& Volume, const FProduct& Product, FTransform& ActorTransform, double Cap, int32 Iterations)
	{
		TArray<FVector> Points;
		for (int32 Step = 0; Step <= Iterations; ++Step)
		{
			TransformPoints(Product, ActorTransform, Points);
			FVector Push;
			bool bCap = false;
			const double Depth = GetViolation(Volume, Points, Cap, Push, bCap);
			if (Depth <= 0.0)
			{
				return true;
			}
			if (bCap || Step == Iterations)
			{
				return false;
			}
			ActorTransform.AddToTranslation(Push * (Depth + UE_KINDA_SMALL_NUMBER));
		}
		return false;
	}

	FQuat RandomRotation(const FVolume& Volume, FRandomStream& Stream, float YawRange, float TiltRange)
	{
		const double Yaw = Stream.FRandRange(-YawRange, YawRange);
		const double TiltHeading = Stream.FRandRange(0.0, 360.0);
		const double Tilt = Stream.FRandRange(0.0, TiltRange);
		const FQuat YawTurn(FVector::UpVector, FMath::DegreesToRadians(Yaw));
		const FVector TiltAxis(FMath::Cos(FMath::DegreesToRadians(TiltHeading)), FMath::Sin(FMath::DegreesToRadians(TiltHeading)), 0.0);
		const FQuat TiltTurn(TiltAxis, FMath::DegreesToRadians(Tilt));
		return Volume.Frame * TiltTurn * YawTurn;
	}

	FWB_CrateFillPlacement MakePlacement(const FProduct& Product, const FTransform& ActorTransform)
	{
		FWB_CrateFillPlacement Placement;
		Placement.Product = Product.Class;
		Placement.Mesh = Product.Mesh;
		Placement.ActorTransform = ActorTransform;
		Placement.MeshTransform = Product.MeshToActor * ActorTransform;
		return Placement;
	}

	/** Top corners of the bed collision: the walls cut at the bed height; above the rim, the opening raised along the floor normal. */
	TArray<FVector> GetBedTopCorners(const FVolume& Volume, double BedHeight)
	{
		TArray<FVector> Top;
		for (int32 I = 0; I < 4; ++I)
		{
			const FVector& Floor = Volume.FloorCorners[I];
			const FVector& Rim = Volume.RimCorners[I];
			const double FloorHeight = Volume.Height(Floor);
			const double RimHeight = Volume.Height(Rim);
			if (BedHeight <= RimHeight)
			{
				const double Alpha = (BedHeight - FloorHeight) / FMath::Max(RimHeight - FloorHeight, UE_KINDA_SMALL_NUMBER);
				Top.Add(FMath::Lerp(Floor, Rim, Alpha));
			}
			else
			{
				Top.Add(Rim + Volume.Up * (BedHeight - RimHeight));
			}
		}
		return Top;
	}

	/** Builds the static bed: layers of products on a staggered grid, each one pushed inside the walls or left out. */
	void BuildBed(const FVolume& Volume, const UWB_CrateFillRecipe* Recipe, const TArray<FProduct>& Products, double BedHeight,
		int32 FitIterations, int32 BedPoseTries, FRandomStream& Stream, FWB_CrateFillReport& Report)
	{
		double HalfSize = 0.0;
		double Weights = 0.0;
		for (const FProduct& Product : Products)
		{
			HalfSize += Product.HalfSize * Product.Weight;
			Weights += Product.Weight;
		}
		HalfSize /= FMath::Max(Weights, UE_KINDA_SMALL_NUMBER);
		const double Spacing = 2.0 * HalfSize / FMath::Max(Recipe->BedDensity, 0.1f);
		const double Cap = BedHeight + Recipe->BedRelief;
		const double LayerStep = Spacing * 0.82;

		TArray<double> Layers;
		for (double Height = HalfSize; Height + HalfSize <= Cap + UE_KINDA_SMALL_NUMBER; Height += LayerStep)
		{
			Layers.Add(Height);
		}
		if (Layers.IsEmpty())
		{
			Layers.Add(FMath::Max(Cap - HalfSize, 0.0));
		}
		if (Recipe->BedVisibleLayers > 0 && Layers.Num() > Recipe->BedVisibleLayers)
		{
			Layers.RemoveAt(0, Layers.Num() - Recipe->BedVisibleLayers);
		}

		// Extent of the crate in the floor plane.
		double MinX = TNumericLimits<double>::Max();
		double MaxX = TNumericLimits<double>::Lowest();
		double MinY = MinX;
		double MaxY = MaxX;
		for (const TArray<FVector>* Contour : {&Volume.FloorCorners, &Volume.RimCorners})
		{
			for (const FVector& Corner : *Contour)
			{
				const FVector Local = Corner - Volume.Origin;
				MinX = FMath::Min(MinX, FVector::DotProduct(Local, Volume.X));
				MaxX = FMath::Max(MaxX, FVector::DotProduct(Local, Volume.X));
				MinY = FMath::Min(MinY, FVector::DotProduct(Local, Volume.Y));
				MaxY = FMath::Max(MaxY, FVector::DotProduct(Local, Volume.Y));
			}
		}

		const double RowStep = Spacing * 0.866;
		const double Jitter = Spacing * Recipe->BedJitter;
		TArray<FVector> Center;
		for (int32 Layer = 0; Layer < Layers.Num(); ++Layer)
		{
			// Each layer shifts by half a cell so it nests in the gaps of the layer below.
			const double LayerShiftX = (Layer % 2) * Spacing * 0.5;
			const double LayerShiftY = (Layer % 2) * RowStep / 3.0;
			int32 Row = 0;
			for (double Y = MinY + HalfSize + LayerShiftY; Y <= MaxY - HalfSize * 0.5; Y += RowStep, ++Row)
			{
				for (double X = MinX + HalfSize + LayerShiftX + (Row % 2) * Spacing * 0.5; X <= MaxX - HalfSize * 0.5; X += Spacing)
				{
					const FProduct& Product = PickProduct(Products, Stream);
					const double JitterX = Stream.FRandRange(-Jitter, Jitter);
					const double JitterY = Stream.FRandRange(-Jitter, Jitter);
					const double JitterZ = Stream.FRandRange(-Jitter, Jitter) * 0.25;
					const FVector Location = Volume.Origin + Volume.X * (X + JitterX) + Volume.Y * (Y + JitterY) + Volume.Up * (Layers[Layer] + JitterZ);

					// Grid points well outside the crate (a tapered or slanted crate) are skipped, not counted.
					Center = {Location};
					FVector Push;
					bool bCap = false;
					if (GetViolation(Volume, Center, Cap, Push, bCap) > Product.HalfSize)
					{
						continue;
					}
					// A product too tall for the bed in this pose gets another pose before its spot is left empty.
					bool bFitted = false;
					for (int32 Pose = 0; Pose < BedPoseTries && !bFitted; ++Pose)
					{
						const FQuat Rotation = RandomRotation(Volume, Stream, Recipe->YawRange, Recipe->TiltRange);
						// The grid point is the center of the product, not its pivot.
						FTransform Transform(Rotation, Location - Rotation.RotateVector(Product.Center));
						if (Layer == Layers.Num() - 1)
						{
							// The top layer reaches the bed collision: its tops end between the bed height and the relief, so the free
							// objects resting on the collision lie on fruit, not on air.
							double Top = TNumericLimits<double>::Lowest();
							for (const FVector& Point : Product.Points)
							{
								Top = FMath::Max(Top, Volume.Height(Transform.TransformPosition(Point)));
							}
							const double Wanted = BedHeight + Stream.FRandRange(0.0, Recipe->BedRelief);
							Transform.AddToTranslation(Volume.Up * (Wanted - Top));
						}
						if (FitInside(Volume, Product, Transform, Cap, FitIterations))
						{
							Report.Bed.Add(MakePlacement(Product, Transform));
							bFitted = true;
						}
					}
					if (!bFitted)
					{
						++Report.BedLeftOut;
					}
				}
			}
		}
		Report.BedInstances = Report.Bed.Num();
	}

	UStaticMeshComponent* MakeMeshComponent(AActor* Crate, USceneComponent* Parent, const FProduct& Product, bool bQueryCollision)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Crate, NAME_None, PreviewFlags);
		Mesh->ComponentTags.Add(PreviewTag);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Product.Mesh);
		for (int32 Slot = 0; Slot < Product.Materials.Num(); ++Slot)
		{
			Mesh->SetMaterial(Slot, Product.Materials[Slot]);
		}
		if (bQueryCollision)
		{
			Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
		else
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetupAttachment(Parent);
		Mesh->RegisterComponent();
		return Mesh;
	}

	/** Removes the preview components of a crate. True when there were some. */
	bool RemovePreview(AActor* Crate)
	{
		TInlineComponentArray<UActorComponent*> Components;
		Crate->GetComponents(Components);
		bool bRemoved = false;
		for (UActorComponent* Component : Components)
		{
			if (Component && Component->ComponentHasTag(PreviewTag))
			{
				Component->DestroyComponent();
				bRemoved = true;
			}
		}
		LastReports().Remove(Crate);
		return bRemoved;
	}

	/**
	 * Places the free layer: each object drops along the floor normal onto the bed collision or onto the objects already placed, and must stay
	 * inside the walls and under the maximum fill height without touching the crate collision. The placed objects stay as the preview.
	 */
	void BuildFreeLayer(const FVolume& Volume, const UWB_CrateFillRecipe* Recipe, const TArray<FProduct>& Products, double SupportHeight,
		const TArray<FVector>& SupportCorners, AActor* Crate, USceneComponent* Frame, FRandomStream& Stream, FWB_CrateFillReport& Report)
	{
		const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(WBCrateFill), false);
		const FTransform FrameToWorld = Frame->GetComponentTransform();

		// The crate's own collision: a pose that touches it is refused (a collision that closes the opening refuses every pose).
		TArray<UPrimitiveComponent*> Obstacles;
		TInlineComponentArray<UPrimitiveComponent*> Primitives;
		Crate->GetComponents(Primitives);
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			if (Primitive->IsQueryCollisionEnabled() && !Primitive->ComponentHasTag(PreviewTag) && Primitive->GetBodyInstance()
				&& Primitive->GetBodyInstance()->IsValidBodyInstance())
			{
				Obstacles.Add(Primitive);
			}
		}

		// One probe per product class gives its collision to the overlap tests; the placed objects keep theirs.
		TMap<const FProduct*, UStaticMeshComponent*> Probes;
		TArray<UStaticMeshComponent*> Placed;
		ON_SCOPE_EXIT
		{
			for (const TPair<const FProduct*, UStaticMeshComponent*>& Probe : Probes)
			{
				Probe.Value->DestroyComponent();
			}
		};

		TMap<FString, int32> Causes;
		TArray<FVector> Points;
		const double Step = FMath::Max(0.1f, Settings->CrateFillDropStep);
		for (int32 Index = 0; Index < Report.FreeTarget; ++Index)
		{
			const FProduct& Product = PickProduct(Products, Stream);
			UStaticMeshComponent*& Probe = Probes.FindOrAdd(&Product);
			if (!Probe)
			{
				Probe = MakeMeshComponent(Crate, Frame, Product, true);
				Probe->SetVisibility(false);
				if (!Probe->GetBodyInstance()->IsValidBodyInstance())
				{
					Report.Result.AddError(FString::Printf(TEXT("%s: no physics body for the overlap tests (the preview world has no physics)."),
						*Product.Class->GetName()), FSoftObjectPath(Product.Class.Get()));
					return;
				}
			}

			bool bPlaced = false;
			for (int32 Attempt = 0; Attempt < Settings->CrateFillMaxAttempts && !bPlaced; ++Attempt)
			{
				// A random point of the bed top, and a random pose.
				const double U = Stream.FRand();
				const double V = Stream.FRand();
				const FQuat Rotation = RandomRotation(Volume, Stream, Recipe->YawRange, Recipe->TiltRange);
				FVector Spot = FMath::Lerp(FMath::Lerp(SupportCorners[0], SupportCorners[1], U), FMath::Lerp(SupportCorners[3], SupportCorners[2], U), V);
				Spot += Volume.Up * (SupportHeight - Volume.Height(Spot));

				double Lowest = TNumericLimits<double>::Max();
				double Highest = TNumericLimits<double>::Lowest();
				for (const FVector& Point : Product.Points)
				{
					const double Height = FVector::DotProduct(Rotation.RotateVector(Point), Volume.Up);
					Lowest = FMath::Min(Lowest, Height);
					Highest = FMath::Max(Highest, Height);
				}
				const double OnBed = SupportHeight - Lowest + Volume.Tolerance;
				const double AtTop = Volume.MaxHeight - Highest - Volume.Tolerance;
				if (AtTop < OnBed)
				{
					++Causes.FindOrAdd(TEXT("no room under the maximum fill height"));
					continue;
				}

				FTransform Transform(Rotation, Spot + Volume.Up * (OnBed - SupportHeight));
				if (!FitInside(Volume, Product, Transform, Volume.MaxHeight, Settings->CrateFillBedFitIterations))
				{
					++Causes.FindOrAdd(TEXT("does not fit inside the walls"));
					continue;
				}
				const FVector Column = Transform.GetLocation() - Volume.Up * Volume.Height(Transform.GetLocation());
				auto PoseAt = [&](double Height) { return FTransform(Rotation, Column + Volume.Up * Height, Transform.GetScale3D()); };
				auto HitsPlaced = [&](double Height)
				{
					const FTransform World = (Product.MeshToActor * PoseAt(Height)) * FrameToWorld;
					for (UStaticMeshComponent* Other : Placed)
					{
						if (Other->ComponentOverlapComponent(Probe, World.GetLocation(), World.GetRotation(), Query))
						{
							return true;
						}
					}
					return false;
				};

				// Drop from the top: the object rests on the first placed object it meets, else on the bed.
				if (HitsPlaced(AtTop))
				{
					++Causes.FindOrAdd(TEXT("no room left among the other free objects"));
					continue;
				}
				double Free = AtTop;
				double Rest = OnBed;
				while (Free > OnBed)
				{
					const double Next = FMath::Max(OnBed, Free - Step);
					if (HitsPlaced(Next))
					{
						double Blocked = Next;
						for (int32 Halving = 0; Halving < 6; ++Halving)
						{
							const double Middle = 0.5 * (Free + Blocked);
							(HitsPlaced(Middle) ? Blocked : Free) = Middle;
						}
						Rest = Free;
						break;
					}
					Free = Next;
				}

				// An object perched high on other free objects (one contact, gap below) is refused.
				if (Rest + Lowest - SupportHeight > Recipe->FreeStackHeight + Volume.Tolerance * 2.0)
				{
					++Causes.FindOrAdd(TEXT("would rest too high on other free objects"));
					continue;
				}
				const FTransform Final = PoseAt(Rest);
				TransformPoints(Product, Final, Points);
				FVector Push;
				bool bCap = false;
				if (GetViolation(Volume, Points, Volume.MaxHeight, Push, bCap) > 0.0)
				{
					++Causes.FindOrAdd(bCap ? TEXT("no room under the maximum fill height") : TEXT("does not fit inside the walls"));
					continue;
				}
				const FTransform World = (Product.MeshToActor * Final) * FrameToWorld;
				const bool bHitsCrate = Obstacles.ContainsByPredicate([&](UPrimitiveComponent* Obstacle)
				{
					return Obstacle->ComponentOverlapComponent(Probe, World.GetLocation(), World.GetRotation(), Query);
				});
				if (bHitsCrate)
				{
					++Causes.FindOrAdd(TEXT("touches the crate collision"));
					continue;
				}

				UStaticMeshComponent* Object = MakeMeshComponent(Crate, Frame, Product, true);
				Object->SetRelativeTransform(Product.MeshToActor * Final);
				Placed.Add(Object);
				Report.FreeObjects.Add(MakePlacement(Product, Final));
				bPlaced = true;
			}
		}

		Report.FreePlaced = Report.FreeObjects.Num();
		Report.FreeRefused = Report.FreeTarget - Report.FreePlaced;
		Causes.ValueSort([](int32 A, int32 B) { return A > B; });
		for (const TPair<FString, int32>& Cause : Causes)
		{
			Report.RefusalCauses.Add(FString::Printf(TEXT("%s: %d"), *Cause.Key, Cause.Value));
		}
		const int32 TotalTries = [&Causes]() { int32 Sum = 0; for (const TPair<FString, int32>& Cause : Causes) { Sum += Cause.Value; } return Sum; }();
		const int32* CrateHits = Causes.Find(TEXT("touches the crate collision"));
		if (Report.FreePlaced == 0 && Report.FreeTarget > 0 && CrateHits && *CrateHits * 2 > TotalTries)
		{
			Report.Result.AddWarning(TEXT("Most free objects touch the crate collision: check that no collision shape closes the opening of the crate mesh."));
		}
	}

	/** Shows the bed instances (one instanced mesh per product mesh) and the outline of the bed collision. */
	void ShowBed(AActor* Crate, USceneComponent* Frame, const TArray<FProduct>& Products, const FWB_CrateFillReport& Report, bool bShowCollision)
	{
		TMap<UStaticMesh*, UInstancedStaticMeshComponent*> Instanced;
		for (const FWB_CrateFillPlacement& Placement : Report.Bed)
		{
			UInstancedStaticMeshComponent*& Component = Instanced.FindOrAdd(Placement.Mesh);
			if (!Component)
			{
				const FProduct* Product = Products.FindByPredicate([&](const FProduct& Candidate) { return Candidate.Mesh == Placement.Mesh; });
				Component = NewObject<UInstancedStaticMeshComponent>(Crate, NAME_None, PreviewFlags);
				Component->ComponentTags.Add(PreviewTag);
				Component->SetMobility(EComponentMobility::Movable);
				Component->SetStaticMesh(Placement.Mesh);
				for (int32 Slot = 0; Product && Slot < Product->Materials.Num(); ++Slot)
				{
					Component->SetMaterial(Slot, Product->Materials[Slot]);
				}
				Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Component->SetupAttachment(Frame);
				Component->RegisterComponent();
			}
			Component->AddInstance(Placement.MeshTransform, false);
		}

		if (!bShowCollision || Report.BedCollisionCorners.Num() != 8)
		{
			return;
		}
		const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
		ULineBatchComponent* Lines = NewObject<ULineBatchComponent>(Crate, NAME_None, PreviewFlags);
		Lines->ComponentTags.Add(PreviewTag);
		Lines->RegisterComponent();
		const FTransform& FrameToWorld = Frame->GetComponentTransform();
		auto Corner = [&](int32 Index) { return FrameToWorld.TransformPosition(Report.BedCollisionCorners[Index]); };
		for (int32 I = 0; I < 4; ++I)
		{
			const int32 Next = (I + 1) % 4;
			Lines->DrawLine(Corner(I), Corner(Next), Settings->CrateFillBedCollisionColor, SDPG_Foreground, Settings->CrateFillBedCollisionThickness);
			Lines->DrawLine(Corner(I + 4), Corner(Next + 4), Settings->CrateFillBedCollisionColor, SDPG_Foreground, Settings->CrateFillBedCollisionThickness);
			Lines->DrawLine(Corner(I), Corner(I + 4), Settings->CrateFillBedCollisionColor, SDPG_Foreground, Settings->CrateFillBedCollisionThickness);
		}
	}

	/** The crate actor a target points at: a placed crate, or the preview actor of a crate Blueprint (its editor opens when bOpenEditor). */
	AActor* ResolveCrate(UObject* Target, bool bOpenEditor, FString& OutError)
	{
		if (AActor* Actor = Cast<AActor>(Target))
		{
			return Actor;
		}
		UBlueprint* Blueprint = Cast<UBlueprint>(Target);
		if (!Blueprint)
		{
			if (UClass* Class = Cast<UClass>(Target))
			{
				Blueprint = UBlueprint::GetBlueprintFromClass(Class);
			}
		}
		if (!Blueprint || !GEditor)
		{
			OutError = TEXT("choose a crate Blueprint or a placed crate.");
			return nullptr;
		}
		UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		IAssetEditorInstance* Editor = Editors->FindEditorForAsset(Blueprint, false);
		if (!Editor && bOpenEditor)
		{
			Editors->OpenEditorForAsset(Blueprint);
			Editor = Editors->FindEditorForAsset(Blueprint, false);
		}
		if (!Editor || Editor->GetEditorName() != FName(TEXT("BlueprintEditor")))
		{
			OutError = FString::Printf(TEXT("open %s in its Blueprint editor."), *Blueprint->GetName());
			return nullptr;
		}
		FBlueprintEditor* BlueprintEditor = static_cast<FBlueprintEditor*>(Editor);
		AActor* Preview = BlueprintEditor->GetPreviewActor();
		if (!Preview && bOpenEditor)
		{
			// A Blueprint editor just opened builds its preview actor on its first viewport frame: build it now.
			BlueprintEditor->UpdatePreviewActor(Blueprint, true);
			Preview = BlueprintEditor->GetPreviewActor();
		}
		if (!Preview)
		{
			OutError = FString::Printf(TEXT("show the Viewport tab of %s, then try again."), *Blueprint->GetName());
		}
		return Preview;
	}

	FWB_CrateFillReport Finish(FWB_CrateFillReport Report)
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::CrateProfile, Report.Result);
		return Report;
	}

	FWB_CrateFillReport Fail(FWB_CrateFillReport Report, const FString& Why)
	{
		Report.Result.Status = EWB_ToolsStatus::Error;
		Report.Result.Summary = TEXT("Not generated: ") + Why;
		return Finish(Report);
	}
}

FString UWB_CrateFillLibrary::GetRecipeDiagnostic(const UWB_CrateFillRecipe* Recipe)
{
	using namespace WBCrateFill;
	if (!Recipe)
	{
		return TEXT("choose a crate fill recipe.");
	}
	TArray<FProduct> Products;
	FString Error = ReadProducts(Recipe->Products, TEXT("Products"), true, Products);
	if (!Error.IsEmpty())
	{
		return Error;
	}
	if (Products.IsEmpty() && (Recipe->FreeObjectCount > 0 || Recipe->BedProducts.IsEmpty()))
	{
		return TEXT("add a product with a weight above 0 to the recipe.");
	}
	TArray<FProduct> BedProducts;
	Error = ReadProducts(Recipe->GetBedProducts(), Recipe->BedProducts.IsEmpty() ? TEXT("Products") : TEXT("Bed Products"), false, BedProducts);
	if (!Error.IsEmpty())
	{
		return Error;
	}
	if (BedProducts.IsEmpty() && Recipe->BedHeight > 0.f)
	{
		return TEXT("add a bed product with a weight above 0, or set the bed height to 0.");
	}
	return FString();
}

FWB_CrateFillReport UWB_CrateFillLibrary::GenerateCrateFillPreview(UObject* Target, UWB_CrateFillRecipe* Recipe, UWB_CrateFillSettings* Settings,
	int32 Seed, bool bShowBedCollision)
{
	using namespace WBCrateFill;
	FWB_CrateFillReport Report;

	// Everything is checked before the crate is touched.
	FString Error;
	AActor* Crate = ResolveCrate(Target, true, Error);
	if (!Crate)
	{
		return Fail(Report, Error);
	}
	Report.Crate = FSoftObjectPath(Crate);
	if (Crate->GetWorld() && Crate->GetWorld()->IsGameWorld())
	{
		return Fail(Report, TEXT("stop Play In Editor, then preview on the crate of the editor."));
	}
	UWB_CrateProfileComponent* Frame = Crate->FindComponentByClass<UWB_CrateProfileComponent>();
	if (!Frame)
	{
		return Fail(Report, FString::Printf(TEXT("%s has no Crate Profile component."), *Crate->GetName()));
	}
	const UWB_CrateProfile* Profile = Frame->Profile;
	const FString ProfileError = UWB_CrateProfileLibrary::GetProfileDiagnostic(Profile);
	if (!ProfileError.IsEmpty())
	{
		return Fail(Report, TEXT("crate profile: ") + ProfileError);
	}
	Report.Profile = FSoftObjectPath(Profile);
	Report.ProfileRevision = Profile->GetProfileRevision();
	if (!Settings)
	{
		return Fail(Report, TEXT("choose crate fill settings (DA_CrateFillSettings_*)."));
	}
	Error = GetRecipeDiagnostic(Recipe);
	if (!Error.IsEmpty())
	{
		return Fail(Report, TEXT("recipe: ") + Error);
	}
	Report.Recipe = FSoftObjectPath(Recipe);
	TArray<FProduct> Products;
	TArray<FProduct> BedProducts;
	ReadProducts(Recipe->Products, TEXT("Products"), true, Products);
	ReadProducts(Recipe->GetBedProducts(), TEXT("Bed Products"), false, BedProducts);

	const UWB_ToolsDeveloperSettings* ToolSettings = GetDefault<UWB_ToolsDeveloperSettings>();
	const FVolume Volume = BuildVolume(Profile, ToolSettings->CrateFillContactTolerance);
	Report.Seed = Seed == INDEX_NONE ? Recipe->Seed : Seed;
	FRandomStream Stream(Report.Seed);

	RemovePreview(Crate);

	// Bed and its collision.
	Report.BedHeight = FMath::Clamp(Recipe->BedHeight, 0.f, Profile->MaxFillHeight);
	TArray<FVector> SupportCorners = Volume.FloorCorners;
	double SupportHeight = 0.0;
	if (Report.BedHeight > Volume.Tolerance && !BedProducts.IsEmpty())
	{
		SupportCorners = GetBedTopCorners(Volume, Report.BedHeight);
		SupportHeight = Report.BedHeight;
		Report.BedCollisionCorners = Volume.FloorCorners;
		Report.BedCollisionCorners.Append(SupportCorners);
		BuildBed(Volume, Recipe, BedProducts, Report.BedHeight, ToolSettings->CrateFillBedFitIterations,
			ToolSettings->CrateFillBedPoseTries, Stream, Report);
	}
	ShowBed(Crate, Frame, BedProducts, Report, bShowBedCollision);

	// Free layer, capped by the crate settings.
	Report.FreeRequested = Recipe->FreeObjectCount;
	Report.FreeTarget = FMath::Min(Recipe->FreeObjectCount, Settings->MaxFreeObjects);
	if (Report.FreeRequested > Report.FreeTarget)
	{
		Report.Result.AddWarning(FString::Printf(TEXT("The recipe asks for %d free objects: capped to %d by %s."),
			Report.FreeRequested, Report.FreeTarget, *Settings->GetName()), FSoftObjectPath(Settings));
	}
	if (Report.FreeTarget > 0)
	{
		BuildFreeLayer(Volume, Recipe, Products, SupportHeight, SupportCorners, Crate, Frame, Stream, Report);
	}
	if (Report.Result.HasErrors())
	{
		RemovePreview(Crate);
		return Fail(Report, Report.Result.JoinMessages(EWB_ToolsStatus::Error));
	}

	const FString Counts = FString::Printf(TEXT("bed %d instances (%d left out), free layer %d / %d"),
		Report.BedInstances, Report.BedLeftOut, Report.FreePlaced, Report.FreeTarget);
	if (Report.FreeRefused > 0)
	{
		Report.Result.Status = EWB_ToolsStatus::Warning;
		Report.Result.Summary = FString::Printf(TEXT("Partial fill, seed %d: %s, %d missing (%s). Preview only, nothing saved."),
			Report.Seed, *Counts, Report.FreeRefused, *FString::Join(Report.RefusalCauses, TEXT(", ")));
	}
	else
	{
		Report.Result.Status = Report.Result.Count(EWB_ToolsStatus::Warning) > 0 ? EWB_ToolsStatus::Warning : EWB_ToolsStatus::Success;
		Report.Result.Summary = FString::Printf(TEXT("Filled, seed %d: %s. Preview only, nothing saved."), Report.Seed, *Counts);
	}
	LastReports().Add(Crate, Report);
	return Finish(Report);
}

FWB_ToolResult UWB_CrateFillLibrary::ClearCrateFillPreview(UObject* Target)
{
	using namespace WBCrateFill;
	FString Error;
	AActor* Crate = ResolveCrate(Target, false, Error);
	FWB_ToolResult Result;
	if (!Crate)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Neutral, TEXT("No preview to clear: ") + Error);
	}
	else
	{
		Result = RemovePreview(Crate)
			? FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("Preview of %s cleared."), *Crate->GetName()))
			: FWB_ToolResult::Make(EWB_ToolsStatus::Neutral, FString::Printf(TEXT("%s shows no preview."), *Crate->GetName()));
	}
	FWB_ToolsEditorUtils::Report(WBToolIds::CrateProfile, Result);
	return Result;
}

FWB_CrateFillReport UWB_CrateFillLibrary::GetCrateFillPreview(UObject* Target)
{
	using namespace WBCrateFill;
	FWB_CrateFillReport Empty;
	FString Error;
	AActor* Crate = ResolveCrate(Target, false, Error);
	const FWB_CrateFillReport* Last = Crate ? LastReports().Find(Crate) : nullptr;
	if (!Last)
	{
		Empty.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Neutral, TEXT("No preview: pick a recipe and settings, then Generate."));
		return Empty;
	}
	// A recompiled Blueprint or a moved crate rebuilds the crate profile component: the preview left on the old one is gone.
	const UWB_CrateProfileComponent* Frame = Crate->FindComponentByClass<UWB_CrateProfileComponent>();
	TInlineComponentArray<USceneComponent*> Components;
	Crate->GetComponents(Components);
	const bool bStale = Components.ContainsByPredicate([Frame](const USceneComponent* Component)
	{
		return Component->ComponentHasTag(PreviewTag) && Component->GetAttachParent() && Component->GetAttachParent() != Frame;
	});
	if (bStale || !Frame)
	{
		RemovePreview(Crate);
		Empty.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Neutral, TEXT("The crate was rebuilt and its preview removed: Generate again."));
		return Empty;
	}
	return *Last;
}

FWB_ToolResult UWB_CrateFillLibrary::SetCrateFillRecipeSeed(UWB_CrateFillRecipe* Recipe, int32 Seed)
{
	FWB_ToolResult Result;
	if (!Recipe)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("Not applied: choose a crate fill recipe."));
	}
	else
	{
		{
			FScopedToolTransaction Transaction(WBToolIds::CrateProfile, LOCTEXT("KeepSeed", "Keep Seed"));
			Recipe->Modify();
			Recipe->Seed = Seed;
			Recipe->PostEditChange();
		}
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("Seed %d written into %s: save the recipe."), Seed, *Recipe->GetName()));
	}
	FWB_ToolsEditorUtils::Report(WBToolIds::CrateProfile, Result);
	return Result;
}

#undef LOCTEXT_NAMESPACE

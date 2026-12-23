// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/CrateProfile/WB_CrateProfileLibrary.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "EditorUtilityLibrary.h"
#include "Engine/Blueprint.h"
#include "Engine/InheritableComponentHandler.h"
#include "Engine/SCS_Node.h"
#include "Engine/Selection.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/StaticMesh.h"
#include "IAssetTools.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Misc/PackageName.h"
#include "Tools/CrateFill/WB_CrateFillLibrary.h"
#include "Tools/CrateProfile/WB_CrateProfile.h"
#include "Tools/CrateProfile/WB_CrateProfileComponent.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsSettings.h"

#define LOCTEXT_NAMESPACE "WBCrateProfile"

namespace WBCrateProfile
{
	constexpr int32 NumCorners = 4;

	FVector Centroid(const TArray<FVector>& Points)
	{
		FVector Sum = FVector::ZeroVector;
		for (const FVector& Point : Points)
		{
			Sum += Point;
		}
		return Sum / FMath::Max(1, Points.Num());
	}

	/** Correction for one contour, empty when usable. OutNormal: unit normal of the contour, toward the rim. */
	FString CheckContour(const TArray<FVector>& Points, const TCHAR* Name, const FVector& UpDir, double Size, double Tolerance,
		double Flatness, double MinSine, FVector& OutNormal)
	{
		for (int32 I = 0; I < NumCorners; ++I)
		{
			if ((Points[(I + 1) % NumCorners] - Points[I]).Size() <= Tolerance)
			{
				return FString::Printf(TEXT("%s: corners %d and %d are on top of each other: separate them."), Name, I + 1, (I + 1) % NumCorners + 1);
			}
		}

		// Area vector of the contour around its centroid: robust when the four corners are not exactly on one plane.
		const FVector Center = Centroid(Points);
		FVector Normal = FVector::ZeroVector;
		for (int32 I = 0; I < NumCorners; ++I)
		{
			Normal += FVector::CrossProduct(Points[I] - Center, Points[(I + 1) % NumCorners] - Center);
		}
		if (Normal.Size() <= Tolerance * Size)
		{
			return FString::Printf(TEXT("%s: the corners cross or line up: put them in order around the contour."), Name);
		}
		Normal.Normalize();
		if (FVector::DotProduct(Normal, UpDir) <= 0.0)
		{
			return FString::Printf(TEXT("%s: the corners turn the wrong way: order them counterclockwise as seen from above."), Name);
		}
		for (int32 I = 0; I < NumCorners; ++I)
		{
			const double Offset = FVector::DotProduct(Points[I] - Center, Normal);
			if (FMath::Abs(Offset) > Flatness)
			{
				return FString::Printf(TEXT("%s: corner %d is %.1f cm off the plane of the contour: flatten it."), Name, I + 1, FMath::Abs(Offset));
			}
		}
		for (int32 I = 0; I < NumCorners; ++I)
		{
			const FVector In = (Points[(I + 1) % NumCorners] - Points[I]).GetSafeNormal();
			const FVector Out = (Points[(I + 2) % NumCorners] - Points[(I + 1) % NumCorners]).GetSafeNormal();
			if (FVector::DotProduct(FVector::CrossProduct(In, Out), Normal) <= MinSine)
			{
				return FString::Printf(TEXT("%s: corner %d folds the contour (crossed edges, inward or aligned corner): move it outward."), Name, (I + 1) % NumCorners + 1);
			}
		}
		OutNormal = Normal;
		return FString();
	}

	/** Transform of an SCS node in the actor frame, from its own and its parents' relative transforms. */
	FTransform GetNodeToActor(const USimpleConstructionScript* SCS, const USCS_Node* Node)
	{
		FTransform Transform = FTransform::Identity;
		for (const USCS_Node* Current = Node; Current; Current = SCS->FindParentNode(const_cast<USCS_Node*>(Current)))
		{
			if (const USceneComponent* Scene = Cast<USceneComponent>(Current->ComponentTemplate))
			{
				Transform = Transform * Scene->GetRelativeTransform();
			}
		}
		return Transform;
	}

	/**
	 * Bounds of the static meshes of a crate, in the frame of its crate profile component. A placed crate gives its real meshes (construction
	 * script applied); a Blueprint gives the meshes of its components and of its parents' components, with its own overrides.
	 */
	FBox GetMeshBoundsInProfileFrame(UObject* Target, UBlueprint* Crate, const UWB_CrateProfileComponent* Component)
	{
		FBox Bounds(ForceInit);
		if (const AActor* Actor = Cast<AActor>(Target))
		{
			const UWB_CrateProfileComponent* Placed = Actor->FindComponentByClass<UWB_CrateProfileComponent>();
			if (!Placed)
			{
				return Bounds;
			}
			TArray<UStaticMeshComponent*> Meshes;
			Actor->GetComponents(Meshes);
			for (const UStaticMeshComponent* Mesh : Meshes)
			{
				if (Mesh->GetStaticMesh())
				{
					const FTransform MeshToProfile = Mesh->GetComponentTransform().GetRelativeTransform(Placed->GetComponentTransform());
					Bounds += Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(MeshToProfile);
				}
			}
			return Bounds;
		}

		FTransform ProfileToActor = FTransform::Identity;
		TArray<TPair<const UStaticMeshComponent*, FTransform>> Meshes;
		UInheritableComponentHandler* Overrides = Crate->GetInheritableComponentHandler(false);
		for (UBlueprint* Blueprint = Crate; Blueprint; Blueprint = UBlueprint::GetBlueprintFromClass(Blueprint->ParentClass))
		{
			const USimpleConstructionScript* SCS = Blueprint->SimpleConstructionScript;
			if (!SCS)
			{
				continue;
			}
			for (USCS_Node* Node : SCS->GetAllNodes())
			{
				UActorComponent* Template = Node->ComponentTemplate;
				if (Blueprint != Crate && Overrides)
				{
					if (UActorComponent* Override = Overrides->GetOverridenComponentTemplate(FComponentKey(Node)))
					{
						Template = Override;
					}
				}
				if (Template == Component)
				{
					ProfileToActor = GetNodeToActor(SCS, Node);
				}
				else if (const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Template))
				{
					Meshes.Emplace(Mesh, GetNodeToActor(SCS, Node));
				}
			}
		}
		for (const TPair<const UStaticMeshComponent*, FTransform>& Mesh : Meshes)
		{
			if (Mesh.Key->GetStaticMesh())
			{
				Bounds += Mesh.Key->GetStaticMesh()->GetBoundingBox().TransformBy(Mesh.Value.GetRelativeTransform(ProfileToActor));
			}
		}
		return Bounds;
	}

	UBlueprint* ResolveBlueprint(UObject* Target)
	{
		if (UBlueprint* Blueprint = Cast<UBlueprint>(Target))
		{
			return Blueprint;
		}
		if (const AActor* Actor = Cast<AActor>(Target))
		{
			return UBlueprint::GetBlueprintFromClass(Actor->GetClass());
		}
		if (UClass* Class = Cast<UClass>(Target))
		{
			return UBlueprint::GetBlueprintFromClass(Class);
		}
		return nullptr;
	}

	/** Copies the profile values into the state, with its diagnostic and the Blueprints that share it. */
	void FillProfile(FWB_CrateProfileState& State, const UWB_CrateProfile* Profile)
	{
		State.Profile = FSoftObjectPath(Profile);
		State.FloorCorners = Profile->FloorCorners;
		State.RimCorners = Profile->RimCorners;
		State.WallMargin = Profile->WallMargin;
		State.MaxFillHeight = Profile->MaxFillHeight;
		State.Revision = Profile->GetProfileRevision();
		State.Diagnostic = UWB_CrateProfileLibrary::GetProfileDiagnostic(Profile);

		const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		TArray<FName> Referencers;
		Registry.GetReferencers(Profile->GetPackage()->GetFName(), Referencers);
		for (const FName& Package : Referencers)
		{
			TArray<FAssetData> Assets;
			Registry.GetAssetsByPackageName(Package, Assets);
			for (const FAssetData& Asset : Assets)
			{
				if (Asset.IsInstanceOf(UBlueprint::StaticClass()))
				{
					State.SharedBy.AddUnique(Asset.GetSoftObjectPath());
				}
			}
		}
	}

	/** Reads a crate or a profile into a state with a silent result. */
	FWB_CrateProfileState ReadState(UObject* Target)
	{
		FWB_CrateProfileState State;
		const UWB_CrateProfile* Profile = Cast<UWB_CrateProfile>(Target);
		if (!Profile)
		{
			UBlueprint* Crate = ResolveBlueprint(Target);
			if (!Crate)
			{
				State.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Neutral, TEXT("Select a crate Blueprint, a placed crate or a crate profile."));
				return State;
			}
			State.Blueprint = FSoftObjectPath(Crate);
			bool bInherited = false;
			const UWB_CrateProfileComponent* Component = UWB_CrateProfileLibrary::FindProfileComponent(Crate, &bInherited);
			if (!Component)
			{
				State.Result = UWB_CrateFillLibrary::IsCrateGroup(Crate)
					? FWB_ToolResult::Make(EWB_ToolsStatus::Neutral,
						FString::Printf(TEXT("%s is a group of crates: assign the compositions of its crates in the Composition section."), *Crate->GetName()))
					: FWB_ToolResult::Make(EWB_ToolsStatus::Warning,
						FString::Printf(TEXT("%s has no Crate Profile component: add one under the crate mesh (Components > Add > Crate Profile)."), *Crate->GetName()));
				return State;
			}
			State.ComponentName = Component->GetName().Replace(TEXT("_GEN_VARIABLE"), TEXT(""));
			Profile = Component->Profile;
			if (!Profile)
			{
				State.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Warning,
					FString::Printf(TEXT("%s has no crate profile: assign the profile of its model or create one."), *Crate->GetName()));
				return State;
			}
		}

		FillProfile(State, Profile);
		const FString Shared = FString::Printf(TEXT("shared by %d Blueprint(s)"), State.SharedBy.Num());
		if (State.Diagnostic.IsEmpty())
		{
			State.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success,
				FString::Printf(TEXT("%s is valid (revision %d), %s."), *Profile->GetName(), State.Revision, *Shared));
		}
		else
		{
			State.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("%s: %s"), *Profile->GetName(), *State.Diagnostic));
			State.Result.AddError(State.Diagnostic, State.Profile);
		}
		return State;
	}

	/** Sends a state to the log and the toast, and returns it. */
	FWB_CrateProfileState Report(FWB_CrateProfileState State)
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::CrateProfile, State.Result);
		return State;
	}

	FWB_CrateProfileState Fail(const FString& Why)
	{
		FWB_CrateProfileState State;
		State.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("Not applied: ") + Why);
		return Report(State);
	}

	/** Writes a profile on a component template and on the components made from it (preview actor, placed crates). */
	void SetComponentProfile(UBlueprint* Crate, UWB_CrateProfileComponent* Component, UWB_CrateProfile* Profile)
	{
		UWB_CrateProfile* Previous = Component->Profile;
		TArray<UObject*> Instances;
		Component->GetArchetypeInstances(Instances);
		Component->Modify();
		Component->Profile = Profile;
		for (UObject* Instance : Instances)
		{
			UWB_CrateProfileComponent* Placed = Cast<UWB_CrateProfileComponent>(Instance);
			if (Placed && Placed->Profile == Previous)
			{
				Placed->Modify();
				Placed->Profile = Profile;
			}
		}
		FBlueprintEditorUtils::MarkBlueprintAsModified(Crate);
	}
}

FString UWB_CrateProfileLibrary::GetProfileDiagnostic(const UWB_CrateProfile* Profile)
{
	using namespace WBCrateProfile;
	if (!Profile)
	{
		return TEXT("Assign a crate profile.");
	}
	const TArray<FVector>& Floor = Profile->FloorCorners;
	const TArray<FVector>& Rim = Profile->RimCorners;
	if (Floor.Num() != NumCorners || Rim.Num() != NumCorners)
	{
		return TEXT("Give exactly four floor corners and four rim corners.");
	}

	FBox Box(ForceInit);
	for (const TArray<FVector>* Contour : {&Floor, &Rim})
	{
		for (const FVector& Point : *Contour)
		{
			if (Point.ContainsNaN())
			{
				return TEXT("Replace the non-finite corner coordinates.");
			}
			Box += Point;
		}
	}
	// Every tolerance is relative to the size of the crate: the same handle drag is judged the same way on a small or a large crate.
	const double Size = Box.GetSize().Size();
	if (Size <= UE_KINDA_SMALL_NUMBER)
	{
		return TEXT("Spread the corners: the profile has no size.");
	}
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	const double Tolerance = Size * Settings->CrateProfileRelativeTolerance;
	const double Flatness = Size * Settings->CrateProfileFlatnessTolerance;
	const double MinSine = FMath::Sin(FMath::DegreesToRadians(Settings->CrateProfileMinCornerAngle));

	FVector UpDir = Centroid(Rim) - Centroid(Floor);
	if (UpDir.Size() <= Tolerance)
	{
		return TEXT("Raise the rim above the floor.");
	}
	UpDir.Normalize();

	FVector FloorNormal;
	FVector RimNormal;
	FString Error = CheckContour(Floor, TEXT("Floor"), UpDir, Size, Tolerance, Flatness, MinSine, FloorNormal);
	if (!Error.IsEmpty())
	{
		return Error;
	}
	Error = CheckContour(Rim, TEXT("Rim"), UpDir, Size, Tolerance, Flatness, MinSine, RimNormal);
	if (!Error.IsEmpty())
	{
		return Error;
	}

	const FVector FloorCenter = Centroid(Floor);
	for (int32 I = 0; I < NumCorners; ++I)
	{
		if (FVector::DotProduct(Rim[I] - Floor[I], FloorNormal) <= Tolerance)
		{
			return FString::Printf(TEXT("Rim corner %d is not above floor corner %d: raise it."), I + 1, I + 1);
		}
		// Each rim corner must stand over its own floor corner: else the walls twist (rim order shifted by one or two corners).
		const FVector OnFloor = Rim[I] - FVector::DotProduct(Rim[I] - FloorCenter, FloorNormal) * FloorNormal;
		int32 Nearest = 0;
		for (int32 J = 1; J < NumCorners; ++J)
		{
			if (FVector::DistSquared(OnFloor, Floor[J]) < FVector::DistSquared(OnFloor, Floor[Nearest]))
			{
				Nearest = J;
			}
		}
		if (Nearest != I)
		{
			return FString::Printf(TEXT("Rim corner %d stands over floor corner %d: shift the rim corners so each one matches its floor corner."), I + 1, Nearest + 1);
		}
	}

	if (!FMath::IsFinite(Profile->MaxFillHeight) || Profile->MaxFillHeight <= Tolerance)
	{
		return TEXT("Set a maximum fill height above zero.");
	}
	double ShortestFloorEdge = TNumericLimits<double>::Max();
	for (int32 I = 0; I < NumCorners; ++I)
	{
		ShortestFloorEdge = FMath::Min(ShortestFloorEdge, (Floor[(I + 1) % NumCorners] - Floor[I]).Size());
	}
	if (!FMath::IsFinite(Profile->WallMargin) || Profile->WallMargin < 0.f || 2.0 * Profile->WallMargin >= ShortestFloorEdge)
	{
		return TEXT("Set a wall margin of zero or more, smaller than half the floor width.");
	}
	return FString();
}

UWB_CrateProfileComponent* UWB_CrateProfileLibrary::FindProfileComponent(UBlueprint* Crate, bool* bOutInherited)
{
	for (UBlueprint* Blueprint = Crate; Blueprint; Blueprint = UBlueprint::GetBlueprintFromClass(Blueprint->ParentClass))
	{
		if (Blueprint->SimpleConstructionScript)
		{
			for (USCS_Node* Node : Blueprint->SimpleConstructionScript->GetAllNodes())
			{
				if (UWB_CrateProfileComponent* Component = Cast<UWB_CrateProfileComponent>(Node->ComponentTemplate))
				{
					if (bOutInherited)
					{
						*bOutInherited = Blueprint != Crate;
					}
					return Component;
				}
			}
		}
	}
	return nullptr;
}

FWB_CrateProfileState UWB_CrateProfileLibrary::GetCrateProfileState(UObject* Target)
{
	return WBCrateProfile::ReadState(Target);
}

FWB_CrateProfileState UWB_CrateProfileLibrary::ValidateCrateProfile(UObject* Target)
{
	return WBCrateProfile::Report(WBCrateProfile::ReadState(Target));
}

FWB_CrateProfileState UWB_CrateProfileLibrary::CreateCrateProfile(UObject* Target, const FString& ProfileName, UWB_CrateProfile* CopyFrom)
{
	using namespace WBCrateProfile;
	UBlueprint* Crate = ResolveBlueprint(Target);
	if (!Crate)
	{
		return Fail(TEXT("choose a crate Blueprint or a placed crate."));
	}
	bool bInherited = false;
	UWB_CrateProfileComponent* Component = FindProfileComponent(Crate, &bInherited);
	if (!Component)
	{
		return Fail(FString::Printf(TEXT("%s has no Crate Profile component: add one under the crate mesh first."), *Crate->GetName()));
	}
	if (bInherited)
	{
		return Fail(FString::Printf(TEXT("the Crate Profile component of %s comes from its parent Blueprint: create the profile there."), *Crate->GetName()));
	}

	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	const FString Folder = Settings->CrateProfileFolder.Path;
	if (Folder.IsEmpty())
	{
		UE_LOG(LogWBTools, Warning, TEXT("[Crate Profile] Crate Profile Folder is empty in Project Settings > Editor > WB Tools."));
		return Fail(TEXT("set Crate Profile Folder in Project Settings > Editor > WB Tools > Crate Profile."));
	}
	FString Name = ProfileName;
	if (Name.IsEmpty())
	{
		FString Model = Crate->GetName();
		Model.RemoveFromStart(TEXT("BP_PO_"));
		Model.RemoveFromStart(TEXT("BP_"));
		Name = Settings->CrateProfilePrefix + Model;
	}
	const FString PackageName = Folder / Name;
	if (FPackageName::DoesPackageExist(PackageName) || FindPackage(nullptr, *PackageName))
	{
		return Fail(FString::Printf(TEXT("%s already exists: assign it, or give another name."), *PackageName));
	}

	// Start values: a copy of another profile, or the bounds of the crate meshes (the designer then moves the handles onto the inner faces).
	TArray<FVector> Floor;
	TArray<FVector> Rim;
	float WallMargin = 0.f;
	float MaxFillHeight = 0.f;
	FString Origin;
	if (CopyFrom)
	{
		Floor = CopyFrom->FloorCorners;
		Rim = CopyFrom->RimCorners;
		WallMargin = CopyFrom->WallMargin;
		MaxFillHeight = CopyFrom->MaxFillHeight;
		Origin = FString::Printf(TEXT("copied from %s"), *CopyFrom->GetName());
	}
	else
	{
		const FBox Bounds = GetMeshBoundsInProfileFrame(Target, Crate, Component);
		if (!Bounds.IsValid)
		{
			return Fail(FString::Printf(TEXT("%s shows no static mesh to start from: select a placed crate, or copy another profile."), *Crate->GetName()));
		}
		const FVector& Min = Bounds.Min;
		const FVector& Max = Bounds.Max;
		Floor = {FVector(Min.X, Min.Y, Min.Z), FVector(Max.X, Min.Y, Min.Z), FVector(Max.X, Max.Y, Min.Z), FVector(Min.X, Max.Y, Min.Z)};
		Rim = {FVector(Min.X, Min.Y, Max.Z), FVector(Max.X, Min.Y, Max.Z), FVector(Max.X, Max.Y, Max.Z), FVector(Min.X, Max.Y, Max.Z)};
		MaxFillHeight = Max.Z - Min.Z;
		Origin = TEXT("started from the mesh bounds: move the handles onto the inner faces");
	}

	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	UWB_CrateProfile* Profile = Cast<UWB_CrateProfile>(AssetTools.CreateAsset(Name, Folder, UWB_CrateProfile::StaticClass(), nullptr));
	if (!Profile)
	{
		return Fail(FString::Printf(TEXT("could not create %s."), *PackageName));
	}
	Profile->FloorCorners = Floor;
	Profile->RimCorners = Rim;
	Profile->WallMargin = WallMargin;
	Profile->MaxFillHeight = MaxFillHeight;
	Profile->MarkPackageDirty();

	{
		// Creating the asset cannot be undone; assigning it can.
		FScopedToolTransaction Transaction(WBToolIds::CrateProfile, LOCTEXT("Assign", "Assign Profile"));
		SetComponentProfile(Crate, Component, Profile);
	}
	FWB_CrateProfileState State = ReadState(Crate);
	State.Result.Summary = FString::Printf(TEXT("Created %s (%s) and assigned it to %s: save both. %s"),
		*Name, *Origin, *Crate->GetName(), *State.Result.Summary);
	return Report(State);
}

FWB_CrateProfileState UWB_CrateProfileLibrary::AssignCrateProfile(UBlueprint* Crate, UWB_CrateProfile* Profile)
{
	using namespace WBCrateProfile;
	if (!Crate)
	{
		return Fail(TEXT("choose a crate Blueprint."));
	}
	bool bInherited = false;
	UWB_CrateProfileComponent* Component = FindProfileComponent(Crate, &bInherited);
	if (!Component)
	{
		return Fail(FString::Printf(TEXT("%s has no Crate Profile component: add one under the crate mesh first."), *Crate->GetName()));
	}
	if (bInherited)
	{
		return Fail(FString::Printf(TEXT("the Crate Profile component of %s comes from its parent Blueprint: assign the profile there."), *Crate->GetName()));
	}
	if (Component->Profile == Profile)
	{
		FWB_CrateProfileState State = ReadState(Crate);
		State.Result.Summary = TEXT("Already assigned. ") + State.Result.Summary;
		return State;
	}
	{
		FScopedToolTransaction Transaction(WBToolIds::CrateProfile, LOCTEXT("Assign", "Assign Profile"));
		SetComponentProfile(Crate, Component, Profile);
	}
	FWB_CrateProfileState State = ReadState(Crate);
	State.Result.Summary = FString::Printf(TEXT("%s assigned to %s: save the Blueprint. %s"),
		Profile ? *Profile->GetName() : TEXT("No profile"), *Crate->GetName(), *State.Result.Summary);
	return Report(State);
}

FWB_CrateProfileState UWB_CrateProfileLibrary::SetCrateProfileCorner(UWB_CrateProfile* Profile, bool bRim, int32 Corner, FVector Location)
{
	using namespace WBCrateProfile;
	if (!Profile)
	{
		return Fail(TEXT("choose a crate profile."));
	}
	TArray<FVector>& Points = bRim ? Profile->RimCorners : Profile->FloorCorners;
	if (!Points.IsValidIndex(Corner - 1))
	{
		return Fail(FString::Printf(TEXT("corner %d does not exist: give 1 to 4."), Corner));
	}
	if (Location.ContainsNaN())
	{
		return Fail(TEXT("give a finite location."));
	}
	{
		FScopedToolTransaction Transaction(WBToolIds::CrateProfile, LOCTEXT("MoveCorner", "Move Corner"));
		Profile->Modify();
		Points[Corner - 1] = Location;
		Profile->PostEditChange();
	}
	FWB_CrateProfileState State = ReadState(Profile);
	State.Result.Summary = FString::Printf(TEXT("%s corner %d moved: save %s. %s"), bRim ? TEXT("Rim") : TEXT("Floor"), Corner,
		*Profile->GetName(), *State.Result.Summary);
	return Report(State);
}

FWB_CrateProfileState UWB_CrateProfileLibrary::SetCrateProfileSettings(UWB_CrateProfile* Profile, float WallMargin, float MaxFillHeight)
{
	using namespace WBCrateProfile;
	if (!Profile)
	{
		return Fail(TEXT("choose a crate profile."));
	}
	if (!FMath::IsFinite(WallMargin) || !FMath::IsFinite(MaxFillHeight) || WallMargin < 0.f || MaxFillHeight < 0.f)
	{
		return Fail(TEXT("give a wall margin and a maximum fill height of zero or more."));
	}
	{
		FScopedToolTransaction Transaction(WBToolIds::CrateProfile, LOCTEXT("Settings", "Change Settings"));
		Profile->Modify();
		Profile->WallMargin = WallMargin;
		Profile->MaxFillHeight = MaxFillHeight;
		Profile->PostEditChange();
	}
	FWB_CrateProfileState State = ReadState(Profile);
	State.Result.Summary = FString::Printf(TEXT("Settings changed: save %s. %s"), *Profile->GetName(), *State.Result.Summary);
	return Report(State);
}

UObject* UWB_CrateProfileLibrary::GetSelectedCrateTarget()
{
	if (GEditor)
	{
		for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
		{
			AActor* Actor = Cast<AActor>(*It);
			UBlueprint* Crate = Actor ? UBlueprint::GetBlueprintFromClass(Actor->GetClass()) : nullptr;
			if (Crate && (FindProfileComponent(Crate) || UWB_CrateFillLibrary::IsCrateGroup(Crate)))
			{
				return Actor;
			}
		}
	}
	for (UObject* Asset : UEditorUtilityLibrary::GetSelectedAssets())
	{
		if (Cast<UBlueprint>(Asset) || Cast<UWB_CrateProfile>(Asset))
		{
			return Asset;
		}
	}
	return nullptr;
}

#undef LOCTEXT_NAMESPACE

// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/FieldLayout/WB_FieldLayoutLibrary.h"

#include "Components/SplineComponent.h"
#include "Editor.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/SCS_Node.h"
#include "Engine/Selection.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/IConsoleManager.h"
#include "Logging/MessageLog.h"
#include "Match/FieldLayout/WB_FieldLayout.h"
#include "Match/FieldLayout/WB_FieldLayoutProfile.h"
#include "Match/WB_TeamGoalComponent.h"
#include "Match/WB_TeamZoneComponent.h"
#include "Misc/PackageName.h"
#include "Misc/UObjectToken.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "ScopedTransaction.h"
#include "Tools/SortLevel/WB_SortLevelLibrary.h"
#include "Tools/SortLevel/WB_SortLevelRules.h"
#include "Tools/WB_ToolsSettings.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBFieldLayoutTool, Log, All);

#define LOCTEXT_NAMESPACE "WBFieldLayoutLibrary"

namespace WBFieldLayoutTool
{
	const TCHAR* DebugCVarName = TEXT("WB.FieldLayout.Debug");
	/** The generated boundaries go this far (cm) past the ends of the field, so they always reach the NavMesh ends (technical margin). */
	constexpr double BoundaryOvershoot = 100.0;
	/** Floor search under the middle of the field: from this high above the goals to this far below (technical). */
	constexpr double FloorTraceUp = 300.0;
	constexpr double FloorTraceDown = 2000.0;
	FDelegateHandle MapOpenedHandle;

	/** Editor world, null during Play In Editor (the map must not change while playing). */
	UWorld* GetEditorWorld(TArray<FString>& OutMessages)
	{
		if (!GEditor)
		{
			return nullptr;
		}
		if (GEditor->PlayWorld)
		{
			OutMessages.Add(TEXT("Stop Play In Editor to change the field layout of the map."));
			return nullptr;
		}
		return GEditor->GetEditorWorldContext().World();
	}

	AWB_FieldLayout* FindLayout(UWorld* World, TArray<FString>& OutMessages)
	{
		TArray<AWB_FieldLayout*> Found;
		for (TActorIterator<AWB_FieldLayout> It(World); It; ++It)
		{
			Found.Add(*It);
		}
		if (Found.Num() > 1)
		{
			OutMessages.Add(FString::Printf(TEXT("%d field layouts in the map: %s is used, delete the others."), Found.Num(), *Found[0]->GetActorLabel()));
		}
		return Found.Num() > 0 ? Found[0] : nullptr;
	}

	bool IsDebugEnabled()
	{
		const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(DebugCVarName);
		return CVar && CVar->GetBool();
	}

	void FillState(FWB_FieldLayoutReport& Report, AWB_FieldLayout* Layout)
	{
		Report.Layout = Layout;
		Report.bDebugEnabled = IsDebugEnabled();
		Report.Issues.Reset();
		Report.NumErrors = 0;
		Report.NumWarnings = 0;
		if (!Layout)
		{
			return;
		}
		const ULevel* Level = Layout->GetLevel();
		Report.LevelName = Level ? FPackageName::GetShortName(Level->GetOutermost()->GetName()) : FString();
		Layout->CollectIssues(Report.Issues);
		for (const FWB_FieldLayoutIssue& Issue : Report.Issues)
		{
			(Issue.bIsError ? Report.NumErrors : Report.NumWarnings)++;
		}
	}

	/** Level that receives a new layout: the sub-level of its root Outliner folder in the Sort Level rules, else the persistent level. */
	ULevel* FindTargetLevel(UWorld* World, FName Folder, TArray<FString>& OutMessages)
	{
		const UWB_SortLevelRules* Rules = UWB_SortLevelLibrary::LoadRules();
		FString Root = Folder.ToString();
		Root.Split(TEXT("/"), &Root, nullptr);
		if (Rules)
		{
			for (const FWB_SortLevelRule& Rule : Rules->LevelRules)
			{
				if (Rule.RootFolder.ToString() != Root || Rule.SubLevelSuffix.IsEmpty())
				{
					continue;
				}
				for (const ULevelStreaming* Streaming : World->GetStreamingLevels())
				{
					ULevel* Level = Streaming ? Streaming->GetLoadedLevel() : nullptr;
					if (Level && FPackageName::GetShortName(Streaming->GetWorldAssetPackageName()).EndsWith(Rule.SubLevelSuffix, ESearchCase::IgnoreCase))
					{
						return Level;
					}
				}
				OutMessages.Add(FString::Printf(TEXT("No loaded sub-level ending with '%s': the field layout was created in the persistent level, run Sort Level."), *Rule.SubLevelSuffix));
			}
		}
		return World->PersistentLevel;
	}

	/** Yaw of the spring arm of the match camera: the top of the screen. false (and a message) when it cannot be read. */
	bool GetCameraYaw(double& OutYaw, TArray<FString>& OutMessages)
	{
		UClass* CameraClass = GetDefault<UWB_ToolsDeveloperSettings>()->SoccerCameraClass.LoadSynchronous();
		if (!CameraClass)
		{
			OutMessages.Add(TEXT("Soccer Camera Class is not set (Project Settings > Editor > WB Tools > Field Layout): the top of the screen is unknown, nothing generated."));
			return false;
		}
		const AActor* CameraDefaults = CameraClass->GetDefaultObject<AActor>();
		if (const USpringArmComponent* Arm = CameraDefaults ? CameraDefaults->FindComponentByClass<USpringArmComponent>() : nullptr)
		{
			OutYaw = Arm->GetRelativeRotation().Yaw;
			return true;
		}
		for (const UBlueprintGeneratedClass* Class = Cast<UBlueprintGeneratedClass>(CameraClass); Class; Class = Cast<UBlueprintGeneratedClass>(Class->GetSuperClass()))
		{
			if (!Class->SimpleConstructionScript)
			{
				continue;
			}
			for (const USCS_Node* Node : Class->SimpleConstructionScript->GetAllNodes())
			{
				if (const USpringArmComponent* Arm = Node ? Cast<USpringArmComponent>(Node->ComponentTemplate) : nullptr)
				{
					OutYaw = Arm->GetRelativeRotation().Yaw;
					return true;
				}
			}
		}
		OutMessages.Add(FString::Printf(TEXT("%s has no Spring Arm: the top of the screen is unknown, nothing generated."), *CameraClass->GetName()));
		return false;
	}
}

FWB_FieldLayoutReport UWB_FieldLayoutLibrary::GetFieldLayoutState()
{
	using namespace WBFieldLayoutTool;
	FWB_FieldLayoutReport Report;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	FillState(Report, World ? FindLayout(World, Report.Messages) : nullptr);
	if (!Report.Layout)
	{
		Report.Messages.Add(TEXT("No field layout in the open map."));
	}
	return Report;
}

FWB_FieldLayoutReport UWB_FieldLayoutLibrary::FindOrCreateFieldLayout()
{
	using namespace WBFieldLayoutTool;
	FWB_FieldLayoutReport Report;
	UWorld* World = GetEditorWorld(Report.Messages);
	if (!World)
	{
		return Report;
	}
	AWB_FieldLayout* Layout = FindLayout(World, Report.Messages);
	if (Layout)
	{
		Report.Messages.Add(FString::Printf(TEXT("Field layout found: %s."), *Layout->GetActorLabel()));
		FillState(Report, Layout);
		return Report;
	}

	UClass* LayoutClass = GetDefault<UWB_ToolsDeveloperSettings>()->FieldLayoutClass.LoadSynchronous();
	if (!LayoutClass)
	{
		Report.Messages.Add(TEXT("Field Layout Class is not set (Project Settings > Editor > WB Tools > Field Layout): nothing created."));
		UE_LOG(LogWBFieldLayoutTool, Warning, TEXT("%s"), *Report.Messages.Last());
		return Report;
	}
	const FName Folder = UWB_SortLevelLibrary::FindFolderForClass(UWB_SortLevelLibrary::LoadRules(), LayoutClass);
	ULevel* Level = FindTargetLevel(World, Folder, Report.Messages);

	const FScopedTransaction Transaction(LOCTEXT("CreateFieldLayout", "Create Field Layout"));
	FActorSpawnParameters Params;
	Params.OverrideLevel = Level;
	Layout = World->SpawnActor<AWB_FieldLayout>(LayoutClass, FTransform::Identity, Params);
	if (!Layout)
	{
		Report.Messages.Add(TEXT("The field layout could not be created."));
		return Report;
	}
	Layout->SetActorLabel(TEXT("FieldLayout"));
	if (Folder.IsNone())
	{
		Report.Messages.Add(TEXT("No Sort Level rule for the field layout class: it was created at the root of the Outliner."));
	}
	else
	{
		Layout->SetFolderPath(Folder);
	}
	Report.Messages.Add(FString::Printf(TEXT("Field layout created in %s. Generate the default layout, then adjust it."), *FPackageName::GetShortName(Level->GetOutermost()->GetName())));
	UE_LOG(LogWBFieldLayoutTool, Log, TEXT("%s"), *Report.Messages.Last());
	FillState(Report, Layout);
	return Report;
}

FWB_FieldLayoutReport UWB_FieldLayoutLibrary::GenerateDefaultLayout(bool bOverwrite)
{
	using namespace WBFieldLayoutTool;
	FWB_FieldLayoutReport Report;
	UWorld* World = GetEditorWorld(Report.Messages);
	if (!World)
	{
		return Report;
	}
	const bool bExisted = FindLayout(World, Report.Messages) != nullptr;
	if (bExisted && !bOverwrite)
	{
		Report.Messages.Add(TEXT("The map already has a field layout: confirm to replace its splines and boxes (bOverwrite)."));
		FillState(Report, FindLayout(World, Report.Messages));
		return Report;
	}

	// Inputs: the two goals, the camera yaw, the profile and the field limits.
	const TArray<UWB_TeamGoalComponent*> Goals = UWB_TeamGoalComponent::GetAllGoals(World);
	if (Goals.Num() != 2)
	{
		Report.Messages.Add(FString::Printf(TEXT("The default layout needs exactly 2 goals in the map (found %d): nothing generated."), Goals.Num()));
		return Report;
	}
	double CameraYaw = 0.0;
	if (!GetCameraYaw(CameraYaw, Report.Messages))
	{
		return Report;
	}
	FWB_FieldLayoutReport Created = FindOrCreateFieldLayout();
	Report.Messages.Append(Created.Messages);
	AWB_FieldLayout* Layout = Created.Layout;
	if (!Layout)
	{
		return Report;
	}
	const UWB_FieldLayoutProfile* Profile = Layout->Profile;
	if (!Profile)
	{
		Report.Messages.Add(TEXT("The field layout has no Profile (DA_FieldLayout_Default expected on BP_FieldLayout): nothing generated."));
		FillState(Report, Layout);
		return Report;
	}

	const FVector GoalA = Goals[0]->GetComponentLocation();
	const FVector GoalB = Goals[1]->GetComponentLocation();
	// Upper is exactly the top of the screen: the layout follows the camera, not the (possibly offset) goals.
	const FVector UpperAxis = FRotator(0.0, CameraYaw, 0.0).Vector();
	FVector Origin((GoalA.X + GoalB.X) * 0.5, (GoalA.Y + GoalB.Y) * 0.5, FMath::Min(GoalA.Z, GoalB.Z));
	// Put the layout on the floor between the goals (Visibility: the floors of the gyms are WorldDynamic).
	FHitResult FloorHit;
	if (World->LineTraceSingleByChannel(FloorHit, Origin + FVector(0.0, 0.0, FloorTraceUp), Origin - FVector(0.0, 0.0, FloorTraceDown), ECC_Visibility))
	{
		Origin.Z = FloorHit.ImpactPoint.Z;
	}
	else
	{
		Report.Messages.Add(TEXT("No floor found under the middle of the field: the layout is at the height of the goals."));
	}

	const FScopedTransaction Transaction(LOCTEXT("GenerateFieldLayout", "Generate Field Layout"));
	Layout->Modify();
	Layout->SetActorLocationAndRotation(Origin, UpperAxis.Rotation());

	// Field limits in field coordinates (X along, Y toward Upper): the old team zones, else the NavMesh bounds.
	FBox2D Limits(ForceInit);
	FBox2D NavLimits(ForceInit);
	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
	{
		const FBox Bounds = It->GetComponentsBoundingBox(true);
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			NavLimits += Layout->ToField(FVector((Corner & 1) ? Bounds.Max.X : Bounds.Min.X, (Corner & 2) ? Bounds.Max.Y : Bounds.Min.Y, 0.0));
		}
	}
	for (TObjectIterator<UWB_TeamZoneComponent> It; It; ++It)
	{
		const AActor* Owner = It->GetOwner();
		if (IsValid(*It) && It->IsRegistered() && It->GetWorld() == World && IsValid(Owner) && !Owner->IsA<AWB_FieldLayout>() && !It->IsTemplate())
		{
			FVector2D AlongRange, AcrossRange;
			Layout->GetZoneFieldRect(*It, AlongRange, AcrossRange);
			Limits += FVector2D(AlongRange.X, AcrossRange.X);
			Limits += FVector2D(AlongRange.Y, AcrossRange.Y);
		}
	}
	// Play area volumes (Field Limit Classes of the WB Tools settings): the union of their bounds.
	FBox2D PlayAreaLimits(ForceInit);
	for (const TSoftClassPtr<AActor>& SoftClass : GetDefault<UWB_ToolsDeveloperSettings>()->FieldLimitClasses)
	{
		UClass* LimitClass = SoftClass.LoadSynchronous();
		if (!LimitClass)
		{
			continue;
		}
		for (TActorIterator<AActor> It(World, LimitClass); It; ++It)
		{
			const FBox Bounds = It->GetComponentsBoundingBox(true);
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				PlayAreaLimits += Layout->ToField(FVector((Corner & 1) ? Bounds.Max.X : Bounds.Min.X, (Corner & 2) ? Bounds.Max.Y : Bounds.Min.Y, 0.0));
			}
		}
	}
	if (Limits.bIsValid)
	{
		Report.Messages.Add(TEXT("Field limits taken from the old team zones (BP_TeamZone). Delete them once the layout is checked."));
	}
	else if (PlayAreaLimits.bIsValid)
	{
		Limits = PlayAreaLimits;
		Report.Messages.Add(TEXT("Field limits taken from the play area volumes (Field Limit Classes)."));
	}
	else if (NavLimits.bIsValid)
	{
		Limits = NavLimits;
		Report.Messages.Add(TEXT("Field limits taken from the NavMesh bounds (no play area volume found)."));
	}
	else
	{
		Report.Messages.Add(TEXT("No old team zone, no play area volume and no NavMeshBoundsVolume: the field limits are unknown, nothing generated."));
		FillState(Report, Layout);
		return Report;
	}

	const double GoalDistance = FVector::Dist2D(GoalA, GoalB);
	const double NeutralHalf = 0.5 * Profile->DefaultNeutralWidthRatio * GoalDistance;
	const double Width = Limits.Max.Y - Limits.Min.Y;
	const double UpperY = Limits.Min.Y + Width * 2.0 / 3.0;
	const double LowerY = Limits.Min.Y + Width / 3.0;
	const double SplineMin = FMath::Min(Limits.Min.X, NavLimits.bIsValid ? NavLimits.Min.X : Limits.Min.X) - BoundaryOvershoot;
	const double SplineMax = FMath::Max(Limits.Max.X, NavLimits.bIsValid ? NavLimits.Max.X : Limits.Max.X) + BoundaryOvershoot;

	for (USplineComponent* Spline : { Layout->UpperBoundary.Get(), Layout->LowerBoundary.Get() })
	{
		const double Y = Spline == Layout->UpperBoundary ? UpperY : LowerY;
		Spline->Modify();
		Spline->ClearSplinePoints(false);
		Spline->AddSplinePoint(FVector(Y, SplineMin, 0.0), ESplineCoordinateSpace::Local, false);
		Spline->AddSplinePoint(FVector(Y, SplineMax, 0.0), ESplineCoordinateSpace::Local, false);
		Spline->SetSplinePointType(0, ESplinePointType::Linear, false);
		Spline->SetSplinePointType(1, ESplinePointType::Linear, true);
		Spline->bSplineHasBeenEdited = true;
	}

	// One box per half: the goal side of Origin, up to the neutral space.
	const double Height = Profile->DefaultZoneHeight;
	const double AcrossCenter = 0.5 * (Limits.Min.Y + Limits.Max.Y);
	auto PlaceZone = [&](UWB_TeamZoneComponent* Zone, double AlongStart, double AlongEnd)
	{
		Zone->Modify();
		Zone->SetRelativeLocationAndRotation(FVector(AcrossCenter, 0.5 * (AlongStart + AlongEnd), 0.5 * Height), FRotator::ZeroRotator);
		Zone->SetBoxExtent(FVector(0.5 * Width, 0.5 * FMath::Abs(AlongEnd - AlongStart), 0.5 * Height));
	};
	PlaceZone(Layout->ZoneSideA, Limits.Min.X, -NeutralHalf);
	PlaceZone(Layout->ZoneSideB, NeutralHalf, Limits.Max.X);

	Layout->PostEditChange();
	Layout->RefreshLayout();
	Layout->MarkPackageDirty();
	Report.Messages.Add(FString::Printf(TEXT("Default layout written: bands in thirds of %.0f cm, neutral space of %.0f cm. Adjust the splines and boxes by hand, then validate and save the map."),
		Width, 2.0 * NeutralHalf));
	UE_LOG(LogWBFieldLayoutTool, Log, TEXT("%s"), *Report.Messages.Last());
	FillState(Report, Layout);
	return Report;
}

FWB_FieldLayoutReport UWB_FieldLayoutLibrary::SetDebugEnabled(bool bEnabled)
{
	using namespace WBFieldLayoutTool;
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(DebugCVarName))
	{
		CVar->Set(bEnabled, ECVF_SetByConsole);
	}
	return GetFieldLayoutState();
}

void UWB_FieldLayoutLibrary::SelectActor(AActor* Actor)
{
	if (!GEditor || !Actor)
	{
		return;
	}
	GEditor->SelectNone(false, true);
	GEditor->SelectActor(Actor, true, true, true);
	GEditor->MoveViewportCamerasToActor(*Actor, false);
}

void UWB_FieldLayoutLibrary::RegisterMapOpenValidation()
{
	WBFieldLayoutTool::MapOpenedHandle = FEditorDelegates::OnMapOpened.AddLambda([](const FString& Filename, bool bAsTemplate)
	{
		UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		TArray<FString> Messages;
		AWB_FieldLayout* Layout = World ? WBFieldLayoutTool::FindLayout(World, Messages) : nullptr;
		if (!Layout)
		{
			return;
		}
		TArray<FWB_FieldLayoutIssue> Issues;
		Layout->CollectIssues(Issues);
		if (Issues.IsEmpty())
		{
			return;
		}
		FMessageLog MapCheck("MapCheck");
		MapCheck.NewPage(LOCTEXT("MapCheckPage", "Field Layout"));
		for (const FWB_FieldLayoutIssue& Issue : Issues)
		{
			TSharedRef<FTokenizedMessage> Message = Issue.bIsError ? MapCheck.Error() : MapCheck.Warning();
			Message->AddToken(FUObjectToken::Create(Issue.Actor ? static_cast<UObject*>(Issue.Actor.Get()) : Layout));
			Message->AddToken(FTextToken::Create(FText::FromString(Issue.Message)));
		}
		MapCheck.Notify(LOCTEXT("MapOpenNotify", "The field layout of this map has problems (WB Tools > Level > Field Layout)."), EMessageSeverity::Warning, true);
	});
}

void UWB_FieldLayoutLibrary::UnregisterMapOpenValidation()
{
	FEditorDelegates::OnMapOpened.Remove(WBFieldLayoutTool::MapOpenedHandle);
}

#undef LOCTEXT_NAMESPACE

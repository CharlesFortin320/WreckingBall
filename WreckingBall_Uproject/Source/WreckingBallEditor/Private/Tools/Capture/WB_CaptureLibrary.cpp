// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Capture/WB_CaptureLibrary.h"

#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Ball/Type/WB_BallType.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "ContentStreaming.h"
#include "Editor.h"
#include "EditorAssetLibrary.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "PreviewScene.h"
#include "RenderingThread.h"
#include "TextureResource.h"
#include "Tools/Capture/WB_CaptureStudioProfile.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/Gym/WB_GymSelectorLibrary.h"
#include "Tools/WB_ToolsSettings.h"
#include "UObject/Package.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_CaptureLibrary)

#define LOCTEXT_NAMESPACE "WBCaptureLibrary"

namespace WBCapture
{
	/** Each icon pixel is the average of N x N rendered pixels: smooth edges without temporal anti-aliasing. Technical, no effect on the look. */
	constexpr int32 IconSupersample = 4;

	FString JoinPath(const FDirectoryPath& Folder, const FString& AssetName)
	{
		FString Path = Folder.Path;
		Path.RemoveFromEnd(TEXT("/"));
		return Path / AssetName;
	}

	FSoftObjectPath ToObjectPath(const FString& AssetPath)
	{
		return FSoftObjectPath(AssetPath + TEXT(".") + FPackageName::GetShortName(AssetPath));
	}

	bool AssetExists(const FString& AssetPath)
	{
		return UEditorAssetLibrary::DoesAssetExist(AssetPath);
	}

	// ---- Settings ----

	struct FBallSettings
	{
		const UWB_CaptureStudioProfile* Studio = nullptr;
		const UWB_ToolsDeveloperSettings* Settings = nullptr;
	};

	bool LoadBallSettings(FBallSettings& Out, FWB_ToolResult& Result)
	{
		const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
		Out.Settings = Settings;
		Out.Studio = Settings->BallIconStudio.LoadSynchronous();
		if (!Out.Studio)
		{
			Result.AddError(TEXT("Ball Icon Studio is not set in Project Settings > Editor > WB Tools > UI Captures."));
		}
		if (Settings->BallIconFolder.Path.IsEmpty() || Settings->BallIconPrefix.IsEmpty())
		{
			Result.AddError(TEXT("Ball Icon Folder or Ball Icon Prefix is empty in Project Settings > Editor > WB Tools > UI Captures."));
		}
		return Result.Status != EWB_ToolsStatus::Error;
	}

	/** Every ball type of the project (UWB_BallType Data Assets), sorted by name. */
	TArray<UWB_BallType*> GetBallTypes()
	{
		TArray<FAssetData> Assets;
		const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		Registry.GetAssetsByClass(UWB_BallType::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses=*/true);
		TArray<UWB_BallType*> BallTypes;
		for (const FAssetData& Asset : Assets)
		{
			if (UWB_BallType* BallType = Cast<UWB_BallType>(Asset.GetAsset()))
			{
				BallTypes.Add(BallType);
			}
		}
		BallTypes.Sort([](const UWB_BallType& A, const UWB_BallType& B) { return A.GetName() < B.GetName(); });
		return BallTypes;
	}

	bool CheckMapShotSettings(const UWB_ToolsDeveloperSettings* Settings, FWB_ToolResult& Result)
	{
		if (Settings->MapShotFolder.Path.IsEmpty() || Settings->MapShotPrefix.IsEmpty() || Settings->MapShotCameraTag.IsNone())
		{
			Result.AddError(TEXT("Map Shot Folder, Map Shot Prefix or Map Shot Camera Tag is empty in Project Settings > Editor > WB Tools > UI Captures."));
			return false;
		}
		return true;
	}

	FString BallIconPath(const UWB_ToolsDeveloperSettings* Settings, const UObject* BallType)
	{
		FString Name = BallType->GetName();
		if (!Settings->BallDataPrefix.IsEmpty())
		{
			Name.RemoveFromStart(Settings->BallDataPrefix);
		}
		return JoinPath(Settings->BallIconFolder, Settings->BallIconPrefix + Name);
	}

	FString MapShotPath(const UWB_ToolsDeveloperSettings* Settings, const FString& MapPackage)
	{
		return JoinPath(Settings->MapShotFolder, Settings->MapShotPrefix + FPackageName::GetShortName(MapPackage));
	}

	TArray<FString> GetOfficialMaps()
	{
		TSet<FString> Excluded;
		for (const TSoftObjectPtr<UWorld>& Map : GetDefault<UWB_ToolsDeveloperSettings>()->MapShotExcludedMaps)
		{
			Excluded.Add(Map.ToSoftObjectPath().GetLongPackageName());
		}
		TArray<FString> Maps;
		for (const FString& Map : UWB_GymSelectorLibrary::GetLevelList())
		{
			if (UWB_GymSelectorLibrary::GetLevelCategoryOfPackage(Map) == EWB_LevelCategory::Official && !Excluded.Contains(Map))
			{
				Maps.Add(Map);
			}
		}
		return Maps;
	}

	// ---- Rendering ----

	/** Settles the assets (shaders, textures, meshes) so the first render is final. */
	void SettleAssets()
	{
		FAssetCompilingManager::Get().FinishAllCompilation();
		IStreamingManager::Get().StreamAllResources(10.f);
	}

	UTextureRenderTarget2D* MakeRenderTarget(int32 Width, int32 Height, ETextureRenderTargetFormat Format)
	{
		UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
		Target->RenderTargetFormat = Format;
		Target->ClearColor = FLinearColor::Transparent;
		Target->InitAutoFormat(Width, Height);
		Target->UpdateResourceImmediate(true);
		return Target;
	}

	USceneCaptureComponent2D* MakeCapture(UTextureRenderTarget2D* Target, ESceneCaptureSource Source, float FOV)
	{
		USceneCaptureComponent2D* Capture = NewObject<USceneCaptureComponent2D>(GetTransientPackage());
		Capture->TextureTarget = Target;
		Capture->CaptureSource = Source;
		Capture->FOVAngle = FOV;
		Capture->bCaptureEveryFrame = false;
		Capture->bCaptureOnMovement = false;
		return Capture;
	}

	/** Writes the pixels (BGRA8, top row first) into a UI texture, created or updated in place, and saves it. */
	UTexture2D* WriteTexture(const FString& AssetPath, int32 Width, int32 Height, const TArray<FColor>& Pixels, bool bHasAlpha, FWB_ToolResult& Result)
	{
		const FSoftObjectPath ObjectPath = ToObjectPath(AssetPath);
		UTexture2D* Texture = nullptr;
		const bool bExisted = AssetExists(AssetPath);
		if (bExisted)
		{
			Texture = Cast<UTexture2D>(ObjectPath.TryLoad());
			if (!Texture)
			{
				Result.AddError(FString::Printf(TEXT("%s exists and is not a Texture 2D: rename or delete it."), *AssetPath), ObjectPath);
				return nullptr;
			}
		}
		else
		{
			UPackage* Package = CreatePackage(*AssetPath);
			Texture = NewObject<UTexture2D>(Package, *FPackageName::GetShortName(AssetPath), RF_Public | RF_Standalone | RF_Transactional);
		}

		Texture->PreEditChange(nullptr);
		Texture->Source.Init(Width, Height, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8*>(Pixels.GetData()));
		Texture->CompressionSettings = TC_EditorIcon;
		Texture->CompressionNoAlpha = !bHasAlpha;
		Texture->LODGroup = TEXTUREGROUP_UI;
		Texture->MipGenSettings = TMGS_NoMipmaps;
		Texture->NeverStream = true;
		Texture->SRGB = true;
		Texture->PostEditChange();
		Texture->MarkPackageDirty();
		if (!bExisted)
		{
			FAssetRegistryModule::AssetCreated(Texture);
		}
		if (!UEditorLoadingAndSavingUtils::SavePackages({ Texture->GetPackage() }, /*bOnlyDirty=*/false))
		{
			Result.AddError(FString::Printf(TEXT("%s could not be saved (read-only file?)."), *AssetPath), ObjectPath);
			return nullptr;
		}
		return Texture;
	}
}

FWB_CaptureReport UWB_CaptureLibrary::PreviewCaptures()
{
	using namespace WBCapture;
	FWB_CaptureReport Report;

	FBallSettings Ball;
	if (LoadBallSettings(Ball, Report.Result))
	{
		for (UWB_BallType* BallType : GetBallTypes())
		{
			FWB_CaptureItem& Item = Report.Items.AddDefaulted_GetRef();
			Item.Kind = EWB_CaptureKind::BallIcon;
			Item.Source = FSoftObjectPath(BallType);
			const FString Path = BallIconPath(Ball.Settings, BallType);
			Item.Texture = ToObjectPath(Path);
			Item.bTextureExists = AssetExists(Path);
		}
	}

	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	if (CheckMapShotSettings(Settings, Report.Result))
	{
		for (const FString& Map : GetOfficialMaps())
		{
			FWB_CaptureItem& Item = Report.Items.AddDefaulted_GetRef();
			Item.Kind = EWB_CaptureKind::MapShot;
			Item.Source = FSoftObjectPath(Map + TEXT(".") + FPackageName::GetShortName(Map));
			const FString Path = MapShotPath(Settings, Map);
			Item.Texture = ToObjectPath(Path);
			Item.bTextureExists = AssetExists(Path);
		}
	}

	int32 NumExisting = 0;
	for (const FWB_CaptureItem& Item : Report.Items)
	{
		NumExisting += Item.bTextureExists ? 1 : 0;
	}
	Report.Result.Summary = FString::Printf(TEXT("%d image(s): %d to create, %d to update."), Report.Items.Num(), Report.Items.Num() - NumExisting, NumExisting);
	if (Report.Result.Status == EWB_ToolsStatus::Neutral)
	{
		Report.Result.Status = EWB_ToolsStatus::Success;
	}
	return Report;
}

FWB_ToolResult UWB_CaptureLibrary::CaptureMeshIcon(const UWB_CaptureStudioProfile* Studio, UStaticMesh* Mesh, UMaterialInterface* MaterialOverride,
	const FString& TextureAssetPath, UTexture2D*& OutTexture)
{
	using namespace WBCapture;
	FWB_ToolResult Result;
	OutTexture = nullptr;
	if (!Studio || !Mesh || TextureAssetPath.IsEmpty())
	{
		Result.AddError(TEXT("A capture needs a studio profile, a mesh and a texture path."));
		return Result;
	}

	// Private studio: its own world with a key light and a sky light, nothing else.
	FPreviewScene::ConstructionValues Values;
	Values.SetCreatePhysicsScene(false);
	Values.SetEditor(false);
	Values.LightRotation = Studio->LightRotation;
	Values.LightBrightness = Studio->LightIntensity;
	Values.SkyBrightness = Studio->SkyIntensity;
	FPreviewScene Scene(Values);
	Scene.SetLightColor(Studio->LightColor.ToFColor(true));

	UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(GetTransientPackage());
	MeshComponent->SetStaticMesh(Mesh);
	MeshComponent->SetForcedLodModel(1);
	if (MaterialOverride)
	{
		for (int32 Slot = 0; Slot < MeshComponent->GetNumMaterials(); ++Slot)
		{
			MeshComponent->SetMaterial(Slot, MaterialOverride);
		}
	}
	Scene.AddComponent(MeshComponent, FTransform(Studio->ObjectRotation));
	Scene.UpdateCaptureContents();

	// Frame the bounding sphere of the object: distance so the sphere plus the margin fills the view.
	const FBoxSphereBounds Bounds = MeshComponent->Bounds;
	const float HalfFOV = FMath::DegreesToRadians(FMath::Clamp(Studio->FieldOfView, 1.f, 170.f) * 0.5f);
	const float Distance = Bounds.SphereRadius * (1.f + Studio->FramingMargin) / FMath::Max(FMath::Sin(HalfFOV), UE_KINDA_SMALL_NUMBER);
	const FRotator ViewRotation(-Studio->CameraPitch, Studio->CameraYaw, 0.f);
	const FVector ViewLocation = Bounds.Origin - ViewRotation.Vector() * Distance;

	const int32 Size = Studio->Resolution;
	const int32 RenderSize = Size * IconSupersample;

	// Pass 1: final color (tonemapped, fixed exposure). Pass 2: scene color, whose alpha is the inverse coverage of the object.
	FPostProcessSettings PostProcess;
	PostProcess.bOverride_AutoExposureMethod = true;
	PostProcess.AutoExposureMethod = AEM_Manual;
	PostProcess.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PostProcess.AutoExposureApplyPhysicalCameraExposure = false;
	PostProcess.bOverride_AutoExposureBias = true;
	PostProcess.AutoExposureBias = Studio->ExposureBias;
	PostProcess.bOverride_MotionBlurAmount = true;
	PostProcess.MotionBlurAmount = 0.f;

	UTextureRenderTarget2D* ColorTarget = MakeRenderTarget(RenderSize, RenderSize, RTF_RGBA8_SRGB);
	UTextureRenderTarget2D* MaskTarget = MakeRenderTarget(RenderSize, RenderSize, RTF_RGBA16f);
	TArray<FColor> Color;
	TArray<FLinearColor> Mask;
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const bool bColorPass = Pass == 0;
		USceneCaptureComponent2D* Capture = MakeCapture(bColorPass ? ColorTarget : MaskTarget, bColorPass ? SCS_FinalColorLDR : SCS_SceneColorHDR, Studio->FieldOfView);
		Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		Capture->ShowOnlyComponent(MeshComponent);
		Capture->PostProcessSettings = PostProcess;
		Capture->PostProcessBlendWeight = 1.f;
		Scene.AddComponent(Capture, FTransform(ViewRotation, ViewLocation));
		// The first render asks for the shaders the studio needs (they compile on demand); wait for them, then render for real.
		Capture->CaptureScene();
		FlushRenderingCommands();
		SettleAssets();
		Capture->CaptureScene();
		FlushRenderingCommands();
		if (bColorPass)
		{
			ColorTarget->GameThread_GetRenderTargetResource()->ReadPixels(Color);
		}
		else
		{
			MaskTarget->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Mask);
		}
		Scene.RemoveComponent(Capture);
	}
	if (Color.Num() != RenderSize * RenderSize || Mask.Num() != RenderSize * RenderSize)
	{
		Result.AddError(FString::Printf(TEXT("The capture of %s returned no image."), *Mesh->GetName()), FSoftObjectPath(Mesh));
		return Result;
	}

	// Downsample: average the color weighted by coverage (the background is black), then divide by the coverage (straight alpha).
	TArray<FColor> Pixels;
	Pixels.SetNumUninitialized(Size * Size);
	const float Samples = float(IconSupersample * IconSupersample);
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			FLinearColor Sum(0.f, 0.f, 0.f, 0.f);
			for (int32 SY = 0; SY < IconSupersample; ++SY)
			{
				for (int32 SX = 0; SX < IconSupersample; ++SX)
				{
					const int32 Index = (Y * IconSupersample + SY) * RenderSize + (X * IconSupersample + SX);
					const float Coverage = FMath::Clamp(1.f - Mask[Index].A, 0.f, 1.f);
					const FColor& C = Color[Index];
					Sum.R += C.R * Coverage;
					Sum.G += C.G * Coverage;
					Sum.B += C.B * Coverage;
					Sum.A += Coverage;
				}
			}
			const float Alpha = Sum.A / Samples;
			const float Divide = Sum.A > UE_KINDA_SMALL_NUMBER ? 1.f / Sum.A : 0.f;
			Pixels[Y * Size + X] = FColor(
				uint8(FMath::Clamp(FMath::RoundToInt(Sum.R * Divide), 0, 255)),
				uint8(FMath::Clamp(FMath::RoundToInt(Sum.G * Divide), 0, 255)),
				uint8(FMath::Clamp(FMath::RoundToInt(Sum.B * Divide), 0, 255)),
				uint8(FMath::Clamp(FMath::RoundToInt(Alpha * 255.f), 0, 255)));
		}
	}

	OutTexture = WriteTexture(TextureAssetPath, Size, Size, Pixels, /*bHasAlpha=*/true, Result);
	if (OutTexture)
	{
		Result.AddSuccess(FString::Printf(TEXT("%s captured into %s."), *Mesh->GetName(), *OutTexture->GetName()), FSoftObjectPath(OutTexture));
	}
	return Result;
}

FWB_CaptureReport UWB_CaptureLibrary::CaptureBallIcons()
{
	using namespace WBCapture;
	FWB_CaptureReport Report;
	auto Finish = [&Report]() -> FWB_CaptureReport
	{
		if (Report.Result.Status == EWB_ToolsStatus::Neutral)
		{
			Report.Result.Status = EWB_ToolsStatus::Success;
		}
		FWB_ToolsEditorUtils::Report(WBToolIds::UICaptures, Report.Result);
		return Report;
	};

	FBallSettings Ball;
	if (!LoadBallSettings(Ball, Report.Result))
	{
		Report.Result.Summary = TEXT("Ball icons not captured: ") + Report.Result.JoinMessages(EWB_ToolsStatus::Error);
		return Finish();
	}
	const TArray<UWB_BallType*> BallTypes = GetBallTypes();
	if (BallTypes.Num() == 0)
	{
		Report.Result.AddError(TEXT("The project has no ball type (UWB_BallType Data Asset)."));
		Report.Result.Summary = TEXT("Ball icons not captured: no ball type.");
		return Finish();
	}

	// The textures are packages written on disk (no undo); the Icon of the ball types is one undo step.
	TArray<UPackage*> ChangedBallTypes;
	int32 NumCaptured = 0;
	{
		FScopedToolTransaction Transaction(WBToolIds::UICaptures, LOCTEXT("CaptureBalls", "Capture Ball Icons"));
		for (UWB_BallType* BallType : BallTypes)
		{
			if (!BallType->PreviewMesh)
			{
				Report.Result.AddWarning(FString::Printf(TEXT("%s has no Preview Mesh: no icon."), *BallType->GetName()), FSoftObjectPath(BallType));
				continue;
			}
			UTexture2D* Texture = nullptr;
			Report.Result.Append(CaptureMeshIcon(Ball.Studio, BallType->PreviewMesh, BallType->PreviewMaterial, BallIconPath(Ball.Settings, BallType), Texture));
			if (!Texture)
			{
				continue;
			}
			FWB_CaptureItem& Item = Report.Items.AddDefaulted_GetRef();
			Item.Kind = EWB_CaptureKind::BallIcon;
			Item.Source = FSoftObjectPath(BallType);
			Item.Texture = FSoftObjectPath(Texture);
			Item.bTextureExists = true;
			++NumCaptured;

			if (BallType->Icon != Texture)
			{
				BallType->Modify();
				BallType->Icon = Texture;
				BallType->MarkPackageDirty();
				ChangedBallTypes.AddUnique(BallType->GetPackage());
			}
		}
	}
	if (ChangedBallTypes.Num() > 0 && !UEditorLoadingAndSavingUtils::SavePackages(ChangedBallTypes, /*bOnlyDirty=*/false))
	{
		Report.Result.AddError(TEXT("The ball types could not be saved (read-only files?)."));
	}

	Report.Result.Summary = FString::Printf(TEXT("%d of %d ball icon(s) captured, %d ball type(s) updated."), NumCaptured, BallTypes.Num(), ChangedBallTypes.Num());
	return Finish();
}

namespace WBCapture
{
	/** Shoots the world open in the editor from its MapShot camera and writes the map shot. */
	bool CaptureMapShotOfWorld(UWorld* World, const FString& MapPackage, FWB_CaptureReport& Report)
	{
		const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
		UCameraComponent* Camera = nullptr;
		int32 NumCameras = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(Settings->MapShotCameraTag))
			{
				if (UCameraComponent* Found = It->FindComponentByClass<UCameraComponent>())
				{
					Camera = Camera ? Camera : Found;
					++NumCameras;
				}
			}
		}
		const FString MapName = FPackageName::GetShortName(MapPackage);
		if (!Camera)
		{
			Report.Result.AddWarning(FString::Printf(TEXT("%s has no camera tagged %s: no map shot. Place a Camera Actor with this tag."),
				*MapName, *Settings->MapShotCameraTag.ToString()));
			return false;
		}
		if (NumCameras > 1)
		{
			Report.Result.AddWarning(FString::Printf(TEXT("%s has %d cameras tagged %s: %s is used."), *MapName, NumCameras,
				*Settings->MapShotCameraTag.ToString(), *Camera->GetOwner()->GetActorLabel()), FSoftObjectPath(Camera->GetOwner()));
		}

		FMinimalViewInfo View;
		Camera->GetCameraView(0.f, View);
		const FIntPoint Size = Settings->MapShotSize;
		UTextureRenderTarget2D* Target = MakeRenderTarget(Size.X, Size.Y, RTF_RGBA8_SRGB);
		USceneCaptureComponent2D* Capture = MakeCapture(Target, SCS_FinalColorLDR, View.FOV);
		Capture->PostProcessSettings = View.PostProcessSettings;
		Capture->PostProcessBlendWeight = View.PostProcessBlendWeight;
		Capture->bAlwaysPersistRenderingState = true;
		Capture->SetWorldLocationAndRotation(View.Location, View.Rotation);
		Capture->RegisterComponentWithWorld(World);

		// The first render asks for the shaders the shot needs (they compile on demand); wait for them, then warm up and keep the last render.
		Capture->CaptureScene();
		FlushRenderingCommands();
		SettleAssets();
		for (int32 Render = 0; Render < FMath::Max(1, Settings->MapShotWarmupRenders); ++Render)
		{
			Capture->CaptureScene();
		}
		FlushRenderingCommands();
		TArray<FColor> Pixels;
		Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
		Capture->UnregisterComponent();
		Capture->MarkAsGarbage();
		if (Pixels.Num() != Size.X * Size.Y)
		{
			Report.Result.AddError(FString::Printf(TEXT("The shot of %s returned no image."), *MapName));
			return false;
		}
		for (FColor& Pixel : Pixels)
		{
			Pixel.A = 255;
		}

		UTexture2D* Texture = WriteTexture(MapShotPath(Settings, MapPackage), Size.X, Size.Y, Pixels, /*bHasAlpha=*/false, Report.Result);
		if (!Texture)
		{
			return false;
		}
		FWB_CaptureItem& Item = Report.Items.AddDefaulted_GetRef();
		Item.Kind = EWB_CaptureKind::MapShot;
		Item.Source = FSoftObjectPath(World);
		Item.Texture = FSoftObjectPath(Texture);
		Item.bTextureExists = true;
		Report.Result.AddSuccess(FString::Printf(TEXT("%s shot into %s."), *MapName, *Texture->GetName()), FSoftObjectPath(Texture));
		return true;
	}

	FWB_CaptureReport FinishMapReport(FWB_CaptureReport& Report)
	{
		if (Report.Result.Status == EWB_ToolsStatus::Neutral)
		{
			Report.Result.Status = EWB_ToolsStatus::Success;
		}
		FWB_ToolsEditorUtils::Report(WBToolIds::UICaptures, Report.Result);
		return Report;
	}
}

FWB_CaptureReport UWB_CaptureLibrary::CaptureOpenMapShot()
{
	using namespace WBCapture;
	FWB_CaptureReport Report;
	if (!CheckMapShotSettings(GetDefault<UWB_ToolsDeveloperSettings>(), Report.Result))
	{
		Report.Result.Summary = TEXT("Map shot not taken: settings missing.");
		return FinishMapReport(Report);
	}
	UWorld* World = FWB_ToolsEditorUtils::GetEditorWorld(Report.Result, TEXT("the map shot"));
	if (!World || !FWB_ToolsEditorUtils::IsMapOpen())
	{
		if (World)
		{
			Report.Result.AddError(TEXT("Open a saved map first."));
		}
		Report.Result.Summary = TEXT("Map shot not taken: no map open.");
		return FinishMapReport(Report);
	}
	const bool bDone = CaptureMapShotOfWorld(World, World->GetOutermost()->GetName(), Report);
	Report.Result.Summary = bDone ? FString::Printf(TEXT("Map shot of %s taken."), *FWB_ToolsEditorUtils::GetOpenMapName())
		: FString::Printf(TEXT("Map shot of %s not taken."), *FWB_ToolsEditorUtils::GetOpenMapName());
	return FinishMapReport(Report);
}

FWB_CaptureReport UWB_CaptureLibrary::CaptureAllMapShots()
{
	using namespace WBCapture;
	FWB_CaptureReport Report;
	if (!CheckMapShotSettings(GetDefault<UWB_ToolsDeveloperSettings>(), Report.Result))
	{
		Report.Result.Summary = TEXT("Map shots not taken: settings missing.");
		return FinishMapReport(Report);
	}
	if (!GEditor || FWB_ToolsEditorUtils::IsPIERunning())
	{
		Report.Result.AddError(TEXT("Stop Play In Editor to take the map shots."));
		Report.Result.Summary = TEXT("Map shots not taken: Play In Editor is running.");
		return FinishMapReport(Report);
	}
	TArray<UPackage*> DirtyMaps;
	FEditorFileUtils::GetDirtyWorldPackages(DirtyMaps);
	if (DirtyMaps.Num() > 0)
	{
		Report.Result.AddError(FString::Printf(TEXT("%s has unsaved changes: save it first (the tool opens other maps)."), *DirtyMaps[0]->GetName()));
		Report.Result.Summary = TEXT("Map shots not taken: unsaved map.");
		return FinishMapReport(Report);
	}

	const TArray<FString> Maps = GetOfficialMaps();
	UWorld* StartWorld = GEditor->GetEditorWorldContext().World();
	const FString StartMap = StartWorld && FWB_ToolsEditorUtils::IsMapOpen() ? StartWorld->GetOutermost()->GetName() : FString();
	int32 NumShot = 0;
	for (const FString& Map : Maps)
	{
		FString Filename;
		if (!FPackageName::TryConvertLongPackageNameToFilename(Map, Filename, FPackageName::GetMapPackageExtension())
			|| !FEditorFileUtils::LoadMap(Filename, /*LoadAsTemplate=*/false, /*bShowProgress=*/true))
		{
			Report.Result.AddError(FString::Printf(TEXT("%s could not be opened."), *Map));
			continue;
		}
		NumShot += CaptureMapShotOfWorld(GEditor->GetEditorWorldContext().World(), Map, Report) ? 1 : 0;
	}
	if (!StartMap.IsEmpty())
	{
		FString Filename;
		if (FPackageName::TryConvertLongPackageNameToFilename(StartMap, Filename, FPackageName::GetMapPackageExtension()))
		{
			FEditorFileUtils::LoadMap(Filename, /*LoadAsTemplate=*/false, /*bShowProgress=*/true);
		}
	}
	Report.Result.Summary = FString::Printf(TEXT("%d of %d official map(s) shot."), NumShot, Maps.Num());
	return FinishMapReport(Report);
}

#undef LOCTEXT_NAMESPACE

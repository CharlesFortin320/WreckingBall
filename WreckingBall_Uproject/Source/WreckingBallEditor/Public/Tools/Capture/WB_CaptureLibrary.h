// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/Framework/WB_ToolResult.h"

#include "WB_CaptureLibrary.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UTexture2D;
class UWB_CaptureStudioProfile;

/** Kind of image made by WB Tools > Content > UI Captures. */
UENUM(BlueprintType)
enum class EWB_CaptureKind : uint8
{
	/** Icon of a ball type, captured in the ball studio (DA_CaptureStudio_Ball). */
	BallIcon UMETA(DisplayName = "Ball icon"),
	/** Shot of an official map, taken from its MapShot camera. */
	MapShot UMETA(DisplayName = "Map shot")
};

/** One image of the UI Captures tool: its source, its texture and whether the texture exists yet. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_CaptureItem
{
	GENERATED_BODY()

	/** Ball icon or map shot. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Captures")
	EWB_CaptureKind Kind = EWB_CaptureKind::BallIcon;

	/** What is captured: the ball type Data Asset, or the map. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Captures")
	FSoftObjectPath Source;

	/** Texture written by the capture (T_Icon_Ball_*, T_MapShot_*). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Captures")
	FSoftObjectPath Texture;

	/** True when the texture already exists: a capture updates it in place. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Captures")
	bool bTextureExists = false;
};

/** Result of the UI Captures tool: the common result and the images listed (preview) or written (capture). */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_CaptureReport
{
	GENERATED_BODY()

	/** Common result: status, one-line summary, messages (click selects the asset). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Captures")
	FWB_ToolResult Result;

	/** Images listed (preview) or captured (capture). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Captures")
	TArray<FWB_CaptureItem> Items;
};

/**
 * WB Tools > Content > UI Captures (devis main-menu-hub, lot I): captures the images the menus show instead of rendering 3D live.
 * Ball icons: each ball type of the project (UWB_BallType) is rendered alone in a private studio (UWB_CaptureStudioProfile) on a transparent
 * background, saved as a texture in the Generated folder and written in the Icon of its ball type. Map shots: each official map is
 * shot from its camera tagged MapShot. Settings in Project Settings > Editor > WB Tools > UI Captures.
 * The textures of the Generated folder belong to the tool: a new capture updates them in place (the preview says which ones).
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_CaptureLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Lists the ball icons and map shots the tool makes, and which textures already exist. Changes nothing. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Captures")
	static FWB_CaptureReport PreviewCaptures();

	/** Captures the icon of every ball type (UWB_BallType), saves the textures and writes each one in the Icon of its ball type. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Captures")
	static FWB_CaptureReport CaptureBallIcons();

	/** Shoots the map open in the editor from its camera tagged MapShot and saves T_MapShot_<Map>. Refused during Play In Editor. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Captures")
	static FWB_CaptureReport CaptureOpenMapShot();

	/**
	 * Opens every official map in turn, shoots it from its camera tagged MapShot, then opens the first map again.
	 * Refused while a map has unsaved changes (save it first) or during Play In Editor.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Captures")
	static FWB_CaptureReport CaptureAllMapShots();

	/**
	 * Generic capture: renders a static mesh alone in a capture studio and saves the image as a UI texture (transparent background).
	 * Creates the texture or updates it in place. For new kinds of icons (cosmetic pieces...).
	 * @param Studio Framing, light and exposure of the capture.
	 * @param Mesh Object to capture.
	 * @param MaterialOverride Material put on every slot of the mesh; none keeps the mesh materials.
	 * @param TextureAssetPath Full asset path of the texture, e.g. /Game/Art/UI/Generated/Balls/T_Icon_Ball_Soccer.
	 * @param OutTexture The texture written, null on failure.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Captures")
	static FWB_ToolResult CaptureMeshIcon(const UWB_CaptureStudioProfile* Studio, UStaticMesh* Mesh, UMaterialInterface* MaterialOverride,
		const FString& TextureAssetPath, UTexture2D*& OutTexture);
};

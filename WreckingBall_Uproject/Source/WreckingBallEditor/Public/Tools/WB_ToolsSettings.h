// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"

#include "WB_ToolsSettings.generated.h"

class AGameModeBase;
class UWorld;
class AWB_FieldLayout;
class AWB_GymSettings;
class UWB_CaptureStudioProfile;
class UWB_CrateFillSettings;
class UWB_PhysicsProfile;
class UWB_SortLevelRules;
class UWB_ToolsMenuData;
class UWB_ToolsStyleProfile;

/** Page of the WB Tools AI Inspector (devis outils de debug de l'IA). */
UENUM()
enum class EWB_AIInspectorPage : uint8
{
	/** Priority ladder of the selected bot and its decision log. */
	Ladder UMETA(DisplayName = "Ladder"),
	/** Every switch and coordinator lock (lot 4). */
	Switches UMETA(DisplayName = "Switches"),
	/** Provoke situations, seed, presets (lot 6). */
	Tests UMETA(DisplayName = "Tests")
};

/**
 * Project Settings > Editor > WB Tools (devis wb-tools): the assets the WB Tools editor menu works with.
 * Editor only. The design team can change every entry without a programmer.
 */
UCLASS(Config = Editor, DefaultConfig, meta = (DisplayName = "WB Tools"))
class WRECKINGBALLEDITOR_API UWB_ToolsDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Extra entries of the WB Tools menu (DA_WBToolsMenu): Editor Utility Widgets and Python scripts added without recompiling. Empty: only the built-in tools are shown and a warning is logged. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	TSoftObjectPtr<UWB_ToolsMenuData> MenuData;

	/** Rules of the Sort Level tool (DA_SortLevelRules): which class goes in which Outliner folder, and which root folder goes in which sub-level. Empty: Sort Level does nothing and logs a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Sort Level")
	TSoftObjectPtr<UWB_SortLevelRules> SortLevelRules;

	/** GameMode put in the World Settings GameMode Override when gym mode is turned on in a map (GM_Gym). Empty: the gym panel refuses to turn gym mode on and logs a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym")
	TSoftClassPtr<AGameModeBase> GymGameMode;

	/** Gym settings actor created in the persistent level when a map has none (BP_GymSettings). Empty: the gym panel refuses to turn gym mode on and logs a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym")
	TSoftClassPtr<AWB_GymSettings> GymSettingsClass;

	/** Folder of the gym maps (/Game/Level/GYM). A map outside it shows a "do not commit in gym mode" reminder while gym mode is on. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym", meta = (ContentDir))
	FDirectoryPath GymMapsFolder;

	/** Gym Mode > Levels lists the maps whose name contains this text (ignoring case), e.g. "Lv" for Lv_000_Soccerfield and LV_AAA_Gym_SoccerField. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym|Levels")
	FString LevelListInclude;

	/** Gym Mode > Levels hides the maps whose name contains this text (ignoring case): "SubLv" hides the sub-levels. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym|Levels")
	FString LevelListExclude;

	/** Regular expression of an official level name, searched in the map name: "^[Ll][Vv]_[0-9][0-9][0-9]_" (Lv_ + 3 digits + _, e.g. Lv_000_Soccerfield). Shown first in Gym Mode > Levels. Do not use braces like {3}: the .ini file drops them. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym|Levels")
	FString OfficialLevelPattern;

	/** Regular expression of a gym level name, searched in the map name: "^[Ll][Vv]_[A-Z][A-Z][A-Z]_" (Lv_ + 3 capital letters + _, e.g. LV_AAA_Gym_SoccerField). Shown second; the other maps are Unsorted. Do not use braces like {3}: the .ini file drops them. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym|Levels")
	FString GymLevelPattern;

	/** Template level of WB Tools > Level > Create Level (Lv_Template): its sub-levels are duplicated for every new level. Its folder is the Templates group of Gym Mode > Levels. */
	UPROPERTY(Config, EditAnywhere, Category = "Create Level")
	TSoftObjectPtr<UWorld> LevelTemplate;

	/** Folder of the official levels (code of 3 digits), e.g. /Game/Level/Game. Gyms (code of 3 letters) go in Gym Maps Folder. */
	UPROPERTY(Config, EditAnywhere, Category = "Create Level", meta = (ContentDir))
	FDirectoryPath GameMapsFolder;

	/** Start of every new level name: "Lv_" gives Lv_100_Bungalow. */
	UPROPERTY(Config, EditAnywhere, Category = "Create Level")
	FString LevelNamePrefix;

	/** Sub-folder of a new level that receives its sub-levels, e.g. SubLevels. */
	UPROPERTY(Config, EditAnywhere, Category = "Create Level")
	FString SubLevelsFolderName;

	/** Field layout actor created by WB Tools > Level > Field Layout when a map has none (BP_FieldLayout). Empty: the panel refuses to create one and logs a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Field Layout")
	TSoftClassPtr<AWB_FieldLayout> FieldLayoutClass;

	/** Camera of the matches (BP_SoccerCamera): the yaw of its spring arm is the top of the screen, so the Upper band of a generated field layout. Empty: generation is refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Field Layout")
	TSoftClassPtr<AActor> SoccerCameraClass;

	/**
	 * Actors whose bounds outline the field (BP_PlayAreaVolume): a generated field layout covers the union of their bounds.
	 * Without any of them in the map, the NavMesh bounds are used.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Field Layout")
	TArray<TSoftClassPtr<AActor>> FieldLimitClasses;

	/** Root of the collection tags (Collection). Its direct children are the master tags shown as checkboxes in WB Tools > Content > Collections. */
	UPROPERTY(Config, EditAnywhere, Category = "Collections")
	FGameplayTag CollectionRootTag;

	/** Master tag of the levels (Collection.Maps): its collection gets the sub-collections Official, Gyms and Unsorted from the level name patterns (Gym > Levels). */
	UPROPERTY(Config, EditAnywhere, Category = "Collections")
	FGameplayTag MapsCollectionTag;

	/** Collection of the Data Assets that have no collection tag at all: tag their class (C++ meta WBCollection, or the Collections button of the Blueprint editor). */
	UPROPERTY(Config, EditAnywhere, Category = "Collections")
	FString UntaggedCollectionName;

	/** Color of the collection of each master tag (Collection.Design, Collection.Environment...), shown in the Content Browser. A master tag without color: its collections have none. */
	UPROPERTY(Config, EditAnywhere, Category = "Collections", meta = (Categories = "Collection"))
	TMap<FGameplayTag, FLinearColor> MasterCollectionColors;

	/** How much darker each sub-collection is than its parent, on the color as seen on screen: 0.2 = 20% darker per level. */
	UPROPERTY(Config, EditAnywhere, Category = "Collections", meta = (ClampMin = "0", ClampMax = "1"))
	float CollectionShadeStep = 0.0f;

	/** Description of the field player AI (devis IA champ): Blackboard keys and Behavior Trees, built by BuildFieldPlayerAI. Path relative to the project folder (Config/WBTools/FieldPlayerAI.json). */
	UPROPERTY(Config, EditAnywhere, Category = "AI Builder")
	FFilePath FieldPlayerAIDescription;

	/** Folder of the assets built from the description (BB_FieldPlayer, BT_FieldPlayer, BT_Lancer). Empty: the build is refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "AI Builder", meta = (ContentDir))
	FDirectoryPath FieldPlayerAIFolder;

	/**
	 * Colors, fonts and sizes of every WB Tools panel (DA_ToolsStyle_Default), shared with the AI debug tools and the future in-game overlay.
	 * Empty: a warning in the log and the class values of the style are used (the AI Inspector says so in its toolbar).
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Style", meta = (DisplayName = "WB Tools Style"))
	TSoftObjectPtr<UWB_ToolsStyleProfile> ToolsStyle;

	/** Seconds between two refreshes of the values of the AI Inspector that change all the time (distances, energy). The decisions refresh on their events. */
	UPROPERTY(Config, EditAnywhere, Category = "AI Inspector", meta = (ClampMin = "0.1", Units = "Seconds"))
	float AIInspectorRefreshInterval = 0.5f;

	/** Folder of the debug presets of the field AI (DA_AIDebugPreset_*, Save current as preset). Empty: saving a preset is refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "AI Inspector", meta = (ContentDir))
	FDirectoryPath AIDebugPresetFolder;

	/** Studio of the ball icons (DA_CaptureStudio_Ball): framing, light, exposure, size. Every ball type of the project (UWB_BallType) gets an icon. Empty: ball icons are refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Ball Icons")
	TSoftObjectPtr<UWB_CaptureStudioProfile> BallIconStudio;

	/** Folder of the ball icons, e.g. /Game/Art/UI/Generated/Balls. Empty: ball icons are refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Ball Icons", meta = (ContentDir))
	FDirectoryPath BallIconFolder;

	/** Start of a ball type name, removed to name its icon: DA_Ball_ makes DA_Ball_Soccer give T_Icon_Ball_Soccer. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Ball Icons")
	FString BallDataPrefix;

	/** Start of a ball icon name (T_Icon_Ball_). */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Ball Icons")
	FString BallIconPrefix;

	/** Folder of the map shots, e.g. /Game/Art/UI/Generated/Maps. Empty: map shots are refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Map Shots", meta = (ContentDir))
	FDirectoryPath MapShotFolder;

	/** Start of a map shot name (T_MapShot_), followed by the map name. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Map Shots")
	FString MapShotPrefix;

	/** Actor tag of the camera that frames the map shot (MapShot). A map without it is skipped with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Map Shots")
	FName MapShotCameraTag;

	/** Official maps that get no map shot (LV_999_Hub: not a match map). They are left out of the list and of Shoot All Official Maps. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Map Shots")
	TArray<TSoftObjectPtr<UWorld>> MapShotExcludedMaps;

	/** Size of a map shot in pixels (1024 x 576 = 16:9). */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Map Shots", meta = (ClampMin = "64", ClampMax = "4096"))
	FIntPoint MapShotSize = FIntPoint(1024, 576);

	/** Renders made before the map shot is kept, so the exposure and the global illumination settle. */
	UPROPERTY(Config, EditAnywhere, Category = "UI Captures|Map Shots", meta = (ClampMin = "1", ClampMax = "256"))
	int32 MapShotWarmupRenders = 32;

	/** Folder of the crate profiles made by WB Tools > Content > Crate Profile (DA_CrateProfile_*). Empty: creating a profile is refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile", meta = (ContentDir))
	FDirectoryPath CrateProfileFolder;

	/** Start of the name of a new crate profile (DA_CrateProfile_), followed by the crate Blueprint name without its BP_PO_ start. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile")
	FString CrateProfilePrefix = TEXT("DA_CrateProfile_");

	/** Smallest distance between two corners, and smallest rim height, as a fraction of the crate size (diagonal of the eight corners). 0.001 = 1.7 mm on a 1.7 m crate. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Validation", meta = (ClampMin = "0", ClampMax = "0.1"))
	float CrateProfileRelativeTolerance = 0.001f;

	/** Largest distance of a corner from the plane of its contour, as a fraction of the crate size. Above it the contour must be flattened. 0.03 = 7 cm on a 1.7 m crate (diagonal 2.45 m). */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Validation", meta = (ClampMin = "0", ClampMax = "1"))
	float CrateProfileFlatnessTolerance = 0.03f;

	/** Smallest angle at a corner of a contour, in degrees. Below it the contour is crossed or its corners are aligned. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Validation", meta = (ClampMin = "0", ClampMax = "45", Units = "Degrees"))
	float CrateProfileMinCornerAngle = 2.f;

	/** Color of the floor contour and its handles in the viewport. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Display")
	FLinearColor CrateProfileFloorColor = FLinearColor::Green;

	/** Color of the rim contour, its handles and the walls in the viewport. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Display")
	FLinearColor CrateProfileRimColor = FLinearColor::Yellow;

	/** Color of the whole profile and of the diagnostic text while the profile is invalid. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Display")
	FLinearColor CrateProfileInvalidColor = FLinearColor::Red;

	/** Color of the handle being edited. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Display")
	FLinearColor CrateProfileSelectedColor = FLinearColor::White;

	/** Thickness of the contour lines, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Display", meta = (ClampMin = "0", ClampMax = "10"))
	float CrateProfileLineThickness = 1.5f;

	/** Size of a corner handle, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Display", meta = (ClampMin = "2", ClampMax = "40"))
	float CrateProfileHandleSize = 12.f;

	/** Position of the diagnostic text in the viewport, in pixels from the top left corner. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Profile|Display")
	FVector2D CrateProfileDiagnosticPosition = FVector2D(20.f, 60.f);

	/** Physics profiles (DA_Physics_*) a crate fill product may use: the Light and Very Light objects. A recipe product with another profile is refused. Empty: every generation is refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill")
	TArray<TSoftObjectPtr<UWB_PhysicsProfile>> CrateFillAllowedPhysicsProfiles;

	/** Crate fill settings (DA_CrateFillSettings_*) picked by the generator when the panel opens. The panel and the MCP tools can pick another one. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill")
	TSoftObjectPtr<UWB_CrateFillSettings> CrateFillDefaultSettings;

	/** Folder of the compositions saved by the generator (DA_CrateFillComposition_*). Empty: saving a composition is refused with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill", meta = (ContentDir))
	FDirectoryPath CrateFillCompositionFolder;

	/** Start of the name of a saved composition (DA_CrateFillComposition_), followed by the name of the variant. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill")
	FString CrateFillCompositionPrefix = TEXT("DA_CrateFillComposition_");

	/** Tries to find a free spot for each free object before it is counted as refused. Higher fills tighter crates but takes longer. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Generation", meta = (ClampMin = "1", ClampMax = "500"))
	int32 CrateFillMaxAttempts = 40;

	/** Tries to fit each bed product inside the walls (pushed away from the wall each time) before it is left out. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Generation", meta = (ClampMin = "1", ClampMax = "10"))
	int32 CrateFillBedFitIterations = 4;

	/** Poses drawn for one bed product (a pose too tall for the bed is drawn again) before its spot is left empty. Higher fills the bed tighter. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Generation", meta = (ClampMin = "1", ClampMax = "20"))
	int32 CrateFillBedPoseTries = 4;

	/** Gap kept between a product and the walls, the floor and the maximum fill height, so resting contacts do not count as overlaps (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Generation", meta = (ClampMin = "0", ClampMax = "5", Units = "Centimeters"))
	float CrateFillContactTolerance = 0.25f;

	/** Step of the vertical drop of a free object onto the bed and the other objects (cm). Keep it below a quarter of the smallest product. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Generation", meta = (ClampMin = "0.1", ClampMax = "10", Units = "Centimeters"))
	float CrateFillDropStep = 1.5f;

	/** Tilt of a filled crate from the vertical, in its placed or assembled pose, past which the report warns that the free objects may slide (degrees). */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Validation", meta = (ClampMin = "0", ClampMax = "90", Units = "Degrees"))
	float CrateFillStableTilt = 15.f;

	/** Color of the outline of the bed collision in the preview. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Display")
	FLinearColor CrateFillBedCollisionColor = FLinearColor(0.f, 0.8f, 1.f);

	/** Thickness of the outline of the bed collision, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Crate Fill|Display", meta = (ClampMin = "0", ClampMax = "10"))
	float CrateFillBedCollisionThickness = 1.5f;

	virtual FName GetCategoryName() const override { return TEXT("Editor"); }
};

/**
 * Editor Preferences > WB Tools: personal settings of WB Tools, saved for this user only (never in a map, never committed).
 */
UCLASS(Config = EditorPerProjectUserSettings, meta = (DisplayName = "WB Tools"))
class WRECKINGBALLEDITOR_API UWB_ToolsUserSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** True: every Play In Editor starts with the Player 1 camera, in any map and GameMode (console variable WB.StartWithPlayer1Camera). Set from WB Tools > Gym Mode. */
	UPROPERTY(Config, EditAnywhere, Category = "Gym")
	bool bPIEStartWithPlayer1Camera = false;

	/** Master tags (Collection.Design, Collection.Environment...) whose collections are built in your local collections. Unchecked ones are removed. Set from WB Tools > Content > Collections. */
	UPROPERTY(Config, EditAnywhere, Category = "Collections", meta = (Categories = "Collection"))
	FGameplayTagContainer EnabledMasterTags;

	/** Page shown when the AI Inspector opens (WB Tools > Debug > AI Inspector). */
	UPROPERTY(Config, EditAnywhere, Category = "AI Inspector")
	EWB_AIInspectorPage DefaultAIInspectorPage = EWB_AIInspectorPage::Ladder;

	/** Channels of the debug texts above the characters you hide (Debug.Overhead.*), given to each Play In Editor. Set from the AI Inspector > Overhead. */
	UPROPERTY(Config, EditAnywhere, Category = "AI Inspector", meta = (Categories = "Debug.Overhead"))
	FGameplayTagContainer HiddenOverheadChannels;

	/** Game speed given to each Play In Editor (1 = normal, 0.5 = half speed), clamped to the limits of Project Settings > Game > WB Debug. Change it live with the AI Inspector slider or WB.Debug.GameSpeed. */
	UPROPERTY(Config, EditAnywhere, Category = "Game Speed", meta = (ClampMin = "0.01", ClampMax = "20"))
	float DefaultGameSpeed = 1.f;

	virtual FName GetContainerName() const override { return TEXT("Editor"); }
	virtual FName GetCategoryName() const override { return TEXT("General"); }
};

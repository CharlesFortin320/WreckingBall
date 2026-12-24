// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Toolsets/WB_ContentToolset.h"
#include "Tools/CrateFill/WB_CrateFillComposition.h"
#include "Tools/CrateFill/WB_CrateFillRecipe.h"
#include "Tools/CrateFill/WB_CrateFillSettings.h"
#include "Tools/CrateProfile/WB_CrateProfile.h"

#include "Editor.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_ContentToolset)

FGameplayTagContainer UWB_ContentToolset::GetCollectionTags(UObject* Asset)
{
	return UWB_CollectionsLibrary::GetCollectionTags(Asset);
}

bool UWB_ContentToolset::SetCollectionTags(UObject* Asset, const FGameplayTagContainer& Tags)
{
	return UWB_CollectionsLibrary::SetCollectionTags(Asset, Tags);
}

FWB_CollectionsReport UWB_ContentToolset::PreviewCollections()
{
	return UWB_CollectionsLibrary::PreviewCollections();
}

FWB_CollectionsReport UWB_ContentToolset::UpdateCollections()
{
	return UWB_CollectionsLibrary::UpdateCollections();
}

TArray<FWB_DebugKeyEntry> UWB_ContentToolset::GetDebugKeys()
{
	return UWB_DebugKeysLibrary::ScanDebugKeys();
}

FWB_ToolResult UWB_ContentToolset::SetDebugKeyDescription(const FString& Asset, FGuid NodeGuid, const FString& Description)
{
	return UWB_DebugKeysLibrary::SetDebugKeyDescription(Asset, NodeGuid, Description);
}

bool UWB_ContentToolset::RunWBToolsScript(const FString& ScriptName)
{
	// A bare file name of the project's WB Tools scripts folder: no path, no other folder.
	if (ScriptName.IsEmpty() || ScriptName.Contains(TEXT("/")) || ScriptName.Contains(TEXT("\\")) || ScriptName.Contains(TEXT("..")) || !ScriptName.EndsWith(TEXT(".py")))
	{
		return false;
	}
	const FString Script = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Python/WBTools") / ScriptName);
	if (!GEditor || !IFileManager::Get().FileExists(*Script))
	{
		return false;
	}
	return GEditor->Exec(nullptr, *FString::Printf(TEXT("py \"%s\""), *Script));
}

FWB_ToolResult UWB_ContentToolset::ImplementInterface(UBlueprint* Blueprint, UClass* Interface)
{
	return UWB_BlueprintInterfaceLibrary::ImplementInterface(Blueprint, Interface);
}

FWB_ToolResult UWB_ContentToolset::RemoveInterface(UBlueprint* Blueprint, UClass* Interface, bool bKeepFunctions)
{
	return UWB_BlueprintInterfaceLibrary::RemoveInterface(Blueprint, Interface, bKeepFunctions);
}

FWB_ToolResult UWB_ContentToolset::SetFunctionParamType(UBlueprint* Blueprint, FName FunctionName, FName ParamName, UScriptStruct* NewStruct)
{
	return UWB_BlueprintSignatureLibrary::SetFunctionParamType(Blueprint, FunctionName, ParamName, NewStruct);
}

FWB_ToolResult UWB_ContentToolset::RefreshAllNodes(UBlueprint* Blueprint)
{
	return UWB_BlueprintSignatureLibrary::RefreshAllNodes(Blueprint);
}

FWB_ToolResult UWB_ContentToolset::ReplaceEnum(UBlueprint* Blueprint, UEnum* OldEnum, UEnum* NewEnum)
{
	return UWB_BlueprintSignatureLibrary::ReplaceEnum(Blueprint, OldEnum, NewEnum);
}

FWB_UIKitReport UWB_ContentToolset::PreviewUIPalette()
{
	return UWB_UIKitLibrary::PreviewUIPalette();
}

FWB_UIKitReport UWB_ContentToolset::ApplyUIPalette()
{
	return UWB_UIKitLibrary::ApplyUIPalette();
}

FWB_ToolResult UWB_ContentToolset::CreateCompositeFont(const FString& AssetPath, const TArray<FWB_UIFontTypeface>& Typefaces)
{
	return UWB_UIKitLibrary::CreateCompositeFont(AssetPath, Typefaces);
}

FWB_CaptureReport UWB_ContentToolset::PreviewUICaptures()
{
	return UWB_CaptureLibrary::PreviewCaptures();
}

FWB_CaptureReport UWB_ContentToolset::CaptureBallIcons()
{
	return UWB_CaptureLibrary::CaptureBallIcons();
}

FWB_CaptureReport UWB_ContentToolset::CaptureOpenMapShot()
{
	return UWB_CaptureLibrary::CaptureOpenMapShot();
}

FWB_CaptureReport UWB_ContentToolset::CaptureAllMapShots()
{
	return UWB_CaptureLibrary::CaptureAllMapShots();
}

FWB_CrateProfileState UWB_ContentToolset::GetCrateProfileState(UObject* Target)
{
	return UWB_CrateProfileLibrary::GetCrateProfileState(Target);
}

FWB_CrateProfileState UWB_ContentToolset::ValidateCrateProfile(UObject* Target)
{
	return UWB_CrateProfileLibrary::ValidateCrateProfile(Target);
}

FWB_CrateProfileState UWB_ContentToolset::CreateCrateProfile(UObject* Target, const FString& ProfileName, UWB_CrateProfile* CopyFrom)
{
	return UWB_CrateProfileLibrary::CreateCrateProfile(Target, ProfileName, CopyFrom);
}

FWB_CrateProfileState UWB_ContentToolset::AssignCrateProfile(UBlueprint* Crate, UWB_CrateProfile* Profile)
{
	return UWB_CrateProfileLibrary::AssignCrateProfile(Crate, Profile);
}

FWB_CrateProfileState UWB_ContentToolset::SetCrateProfileCorner(UWB_CrateProfile* Profile, bool bRim, int32 Corner, FVector Location)
{
	return UWB_CrateProfileLibrary::SetCrateProfileCorner(Profile, bRim, Corner, Location);
}

FWB_CrateProfileState UWB_ContentToolset::SetCrateProfileSettings(UWB_CrateProfile* Profile, float WallMargin, float MaxFillHeight)
{
	return UWB_CrateProfileLibrary::SetCrateProfileSettings(Profile, WallMargin, MaxFillHeight);
}

FWB_CrateFillReport UWB_ContentToolset::GenerateCrateFillPreview(UObject* Target, UWB_CrateFillRecipe* Recipe, UWB_CrateFillSettings* Settings,
	int32 Seed, bool bShowBedCollision)
{
	return UWB_CrateFillLibrary::GenerateCrateFillPreview(Target, Recipe, Settings, Seed, bShowBedCollision);
}

FWB_ToolResult UWB_ContentToolset::ClearCrateFillPreview(UObject* Target)
{
	return UWB_CrateFillLibrary::ClearCrateFillPreview(Target);
}

FWB_CrateFillReport UWB_ContentToolset::GetCrateFillPreview(UObject* Target)
{
	return UWB_CrateFillLibrary::GetCrateFillPreview(Target);
}

FWB_ToolResult UWB_ContentToolset::SetCrateFillRecipeSeed(UWB_CrateFillRecipe* Recipe, int32 Seed)
{
	return UWB_CrateFillLibrary::SetCrateFillRecipeSeed(Recipe, Seed);
}

FWB_CrateFillAssignmentState UWB_ContentToolset::SaveCrateFillComposition(UObject* Target, const FString& Name)
{
	return UWB_CrateFillLibrary::SaveCrateFillComposition(Target, Name);
}

FWB_CrateFillAssignmentState UWB_ContentToolset::OverwriteCrateFillComposition(UObject* Target, UWB_CrateFillComposition* Composition)
{
	return UWB_CrateFillLibrary::OverwriteCrateFillComposition(Target, Composition);
}

FWB_CrateFillAssignmentState UWB_ContentToolset::AssignCrateFillComposition(UObject* Target, FName Crate, UWB_CrateFillComposition* Composition)
{
	return UWB_CrateFillLibrary::AssignCrateFillComposition(Target, Crate, Composition);
}

FWB_CrateFillAssignmentState UWB_ContentToolset::ClearCrateFillOverride(UObject* Target, FName Crate)
{
	return UWB_CrateFillLibrary::ClearCrateFillOverride(Target, Crate);
}

FWB_CrateFillAssignmentState UWB_ContentToolset::GetCrateFillAssignments(UObject* Target)
{
	return UWB_CrateFillLibrary::GetCrateFillAssignments(Target);
}

FWB_CrateFillAssignmentState UWB_ContentToolset::ValidateCrateFill(UObject* Target)
{
	return UWB_CrateFillLibrary::ValidateCrateFill(Target);
}

FWB_CrateFillAssignmentState UWB_ContentToolset::FillCrate(UObject* Target, FName Crate, UWB_CrateFillRecipe* Recipe,
	UWB_CrateFillSettings* Settings, int32 Seed, const FString& Name, bool bOverwrite)
{
	return UWB_CrateFillLibrary::FillCrate(Target, Crate, Recipe, Settings, Seed, Name, bOverwrite);
}

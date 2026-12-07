// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Toolsets/WB_LevelToolset.h"

#include "Gym/WB_GymDefinition.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_LevelToolset)

FWB_NewLevelCheck UWB_LevelToolset::CheckNewLevel(const FString& Code, const FString& Name)
{
	return UWB_LevelCreatorLibrary::CheckNewLevel(Code, Name);
}

FWB_ToolResult UWB_LevelToolset::CreateLevel(const FString& Code, const FString& Name)
{
	return UWB_LevelCreatorLibrary::CreateLevel(Code, Name, /*bPromptSave=*/false);
}

FWB_SortLevelReport UWB_LevelToolset::PreviewSortLevel()
{
	return UWB_SortLevelLibrary::PreviewSortLevel();
}

FWB_SortLevelReport UWB_LevelToolset::ApplySortLevel()
{
	return UWB_SortLevelLibrary::ApplySortLevel();
}

FWB_FieldLayoutReport UWB_LevelToolset::GetFieldLayoutState()
{
	return UWB_FieldLayoutLibrary::GetFieldLayoutState();
}

FWB_FieldLayoutReport UWB_LevelToolset::CreateFieldLayout()
{
	return UWB_FieldLayoutLibrary::FindOrCreateFieldLayout();
}

FWB_FieldLayoutReport UWB_LevelToolset::GenerateDefaultFieldLayout(bool bOverwrite)
{
	return UWB_FieldLayoutLibrary::GenerateDefaultLayout(bOverwrite);
}

FWB_FieldLayoutReport UWB_LevelToolset::ValidateFieldLayout()
{
	return UWB_FieldLayoutLibrary::GetFieldLayoutState();
}

FWB_FieldLayoutReport UWB_LevelToolset::SetFieldLayoutDebug(bool bEnabled)
{
	return UWB_FieldLayoutLibrary::SetDebugEnabled(bEnabled);
}

FWB_GymModeState UWB_LevelToolset::GetGymModeState()
{
	return UWB_GymSelectorLibrary::GetGymModeState();
}

TArray<UWB_GymDefinition*> UWB_LevelToolset::GetGymDefinitions()
{
	return UWB_GymSelectorLibrary::GetGymDefinitions();
}

FWB_GymModeState UWB_LevelToolset::SetGymModeEnabled(bool bEnabled, UWB_GymDefinition* Gym)
{
	return UWB_GymSelectorLibrary::SetGymModeEnabled(bEnabled, Gym);
}

FWB_GymModeState UWB_LevelToolset::SetPlayer1Camera(bool bPlayer1Camera)
{
	return UWB_GymSelectorLibrary::SetPlayer1Camera(bPlayer1Camera);
}

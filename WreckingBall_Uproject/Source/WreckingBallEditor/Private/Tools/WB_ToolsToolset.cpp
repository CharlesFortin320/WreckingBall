// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/WB_ToolsToolset.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "Debug/WB_GameSpeedLibrary.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "Gym/WB_GymDefinition.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_ToolsToolset)

FWB_SortLevelReport UWB_ToolsToolset::PreviewSortLevel()
{
	return UWB_SortLevelLibrary::PreviewSortLevel();
}

FWB_SortLevelReport UWB_ToolsToolset::ApplySortLevel()
{
	return UWB_SortLevelLibrary::ApplySortLevel();
}

FWB_GymModeState UWB_ToolsToolset::GetGymModeState()
{
	return UWB_GymSelectorLibrary::GetGymModeState();
}

TArray<UWB_GymDefinition*> UWB_ToolsToolset::GetGymDefinitions()
{
	return UWB_GymSelectorLibrary::GetGymDefinitions();
}

FWB_GymModeState UWB_ToolsToolset::SetGymModeEnabled(bool bEnabled, UWB_GymDefinition* Gym)
{
	return UWB_GymSelectorLibrary::SetGymModeEnabled(bEnabled, Gym);
}

FWB_GymModeState UWB_ToolsToolset::SetPlayer1Camera(bool bPlayer1Camera)
{
	return UWB_GymSelectorLibrary::SetPlayer1Camera(bPlayer1Camera);
}

TArray<FWB_DebugKeyEntry> UWB_ToolsToolset::GetDebugKeys()
{
	return UWB_DebugKeysLibrary::ScanDebugKeys();
}

bool UWB_ToolsToolset::SetDebugKeyDescription(const FString& Asset, FGuid NodeGuid, const FString& Description)
{
	return UWB_DebugKeysLibrary::SetDebugKeyDescription(Asset, NodeGuid, Description);
}

FGameplayTagContainer UWB_ToolsToolset::GetCollectionTags(UObject* Asset)
{
	return UWB_CollectionsLibrary::GetCollectionTags(Asset);
}

bool UWB_ToolsToolset::SetCollectionTags(UObject* Asset, const FGameplayTagContainer& Tags)
{
	return UWB_CollectionsLibrary::SetCollectionTags(Asset, Tags);
}

FWB_CollectionsReport UWB_ToolsToolset::PreviewCollections()
{
	return UWB_CollectionsLibrary::PreviewCollections();
}

FWB_CollectionsReport UWB_ToolsToolset::UpdateCollections()
{
	return UWB_CollectionsLibrary::UpdateCollections();
}

FWB_NewLevelCheck UWB_ToolsToolset::CheckNewLevel(const FString& Code, const FString& Name)
{
	return UWB_LevelCreatorLibrary::CheckNewLevel(Code, Name);
}

FString UWB_ToolsToolset::CreateLevel(const FString& Code, const FString& Name)
{
	return UWB_LevelCreatorLibrary::CreateLevel(Code, Name, /*bPromptSave=*/false);
}

bool UWB_ToolsToolset::RunWBToolsScript(const FString& ScriptName)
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

FWB_FieldLayoutReport UWB_ToolsToolset::GetFieldLayoutState()
{
	return UWB_FieldLayoutLibrary::GetFieldLayoutState();
}

FWB_FieldLayoutReport UWB_ToolsToolset::CreateFieldLayout()
{
	return UWB_FieldLayoutLibrary::FindOrCreateFieldLayout();
}

FWB_FieldLayoutReport UWB_ToolsToolset::GenerateDefaultFieldLayout(bool bOverwrite)
{
	return UWB_FieldLayoutLibrary::GenerateDefaultLayout(bOverwrite);
}

FWB_FieldLayoutReport UWB_ToolsToolset::ValidateFieldLayout()
{
	return UWB_FieldLayoutLibrary::GetFieldLayoutState();
}

FWB_AIBuildReport UWB_ToolsToolset::BuildFieldPlayerAI()
{
	return UWB_AIBuilderLibrary::BuildFieldPlayerAI();
}

TArray<FWB_AIBotCard> UWB_ToolsToolset::GetAIBots()
{
	return UWB_AIInspectorLibrary::GetAIBots();
}

FWB_AIDecisionSnapshot UWB_ToolsToolset::GetAIBotSnapshot(const FString& BotName)
{
	return UWB_AIInspectorLibrary::GetAIBotSnapshot(BotName);
}

FString UWB_ToolsToolset::GetAIBotLog(const FString& BotName)
{
	return UWB_AIInspectorLibrary::GetAIBotLog(BotName);
}

FString UWB_ToolsToolset::GiveObjectToAIBot(const FString& BotName, const FString& Context, int32 SizeRank)
{
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = Debug ? Debug->FindBotByName(BotName) : nullptr;
	if (!Bot)
	{
		return FString();
	}
	const int64 Value = Context.IsEmpty() ? 0 : StaticEnum<EWB_ThrowContext>()->GetValueByNameString(Context);
	const EWB_ThrowContext ThrowContext = Value == INDEX_NONE ? EWB_ThrowContext::None : static_cast<EWB_ThrowContext>(Value);
	const AActor* Object = Debug->GiveObjectToBot(Bot, ThrowContext, SizeRank);
	return Object ? Object->GetName() : FString();
}

FString UWB_ToolsToolset::SetAIInspectorCamera(const FString& Camera, int32 Orthographic, bool bResetFraming)
{
	return UWB_AIInspectorLibrary::SetCamera(Camera, Orthographic, bResetFraming);
}

FString UWB_ToolsToolset::SelectAIBot(const FString& BotName)
{
	return UWB_AIInspectorLibrary::SelectBot(BotName);
}

FString UWB_ToolsToolset::SetAIGate(const FString& Tag, const FString& Mode, const FString& Scope, const FString& BotName, int32 TeamIndex, float Value)
{
	return UWB_AIInspectorLibrary::SetGate(Tag, Mode, Scope, BotName, TeamIndex, Value);
}

FString UWB_ToolsToolset::ResetAIGates()
{
	return UWB_AIInspectorLibrary::ResetAll();
}

FString UWB_ToolsToolset::SetAIBotPaused(const FString& Bots, bool bPaused)
{
	return UWB_AIInspectorLibrary::SetPaused(Bots, bPaused);
}

FString UWB_ToolsToolset::StepAIBot(const FString& Bots)
{
	return UWB_AIInspectorLibrary::Step(Bots);
}

FString UWB_ToolsToolset::SetAISolo(const FString& BotName)
{
	return UWB_AIInspectorLibrary::SetSolo(BotName);
}

FString UWB_ToolsToolset::SetAIBotMuted(const FString& BotName, bool bMuted)
{
	return UWB_AIInspectorLibrary::SetMuted(BotName, bMuted);
}

FString UWB_ToolsToolset::SetAIDebugLayer(const FString& Layer, bool bOn, int32 ForAllBots)
{
	return UWB_AIInspectorLibrary::SetLayer(Layer, bOn, ForAllBots);
}

FString UWB_ToolsToolset::SetAILabels(const FString& Mode)
{
	return UWB_AIInspectorLibrary::SetLabels(Mode);
}

FString UWB_ToolsToolset::SetGameSpeed(float Speed)
{
	UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
	if (!World)
	{
		return TEXT("No PIE running: start PIE first.");
	}
	const float Applied = Speed < 0.f ? UWB_GameSpeedLibrary::GetGameSpeed(World) : UWB_GameSpeedLibrary::SetGameSpeed(World, Speed);
	return FString::Printf(TEXT("Game speed %.2f."), Applied);
}

FString UWB_ToolsToolset::SetOverheadChannel(const FString& Channel, bool bHidden)
{
	return UWB_AIInspectorLibrary::SetOverheadChannel(Channel, bHidden);
}

FString UWB_ToolsToolset::TriggerAIEvent(const FString& Event, const FString& BotName, FVector Point)
{
	return UWB_AIInspectorLibrary::TriggerEvent(Event, BotName, Point);
}

FString UWB_ToolsToolset::SetAISeed(int32 Seed)
{
	return UWB_AIInspectorLibrary::SetSeed(Seed);
}

FString UWB_ToolsToolset::SaveAIDebugPreset(const FString& Name)
{
	return UWB_AIInspectorLibrary::SavePreset(Name);
}

FString UWB_ToolsToolset::ApplyAIDebugPreset(const FString& Name)
{
	return UWB_AIInspectorLibrary::ApplyPreset(Name);
}

FString UWB_ToolsToolset::GetAIDebugSettings()
{
	const TArray<FString> Settings = UWB_AIInspectorLibrary::GetActiveDebugSettings();
	return FString::Printf(TEXT("Active settings (%d):\n%s\nPresets: %s"), Settings.Num(), *FString::Join(Settings, TEXT("\n")),
		*FString::Join(UWB_AIInspectorLibrary::GetPresetNames(), TEXT(", ")));
}

FWB_FieldLayoutReport UWB_ToolsToolset::SetFieldLayoutDebug(bool bEnabled)
{
	return UWB_FieldLayoutLibrary::SetDebugEnabled(bEnabled);
}

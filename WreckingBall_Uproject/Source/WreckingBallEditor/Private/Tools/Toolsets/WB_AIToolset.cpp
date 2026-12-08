// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Toolsets/WB_AIToolset.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "Debug/WB_GameSpeedLibrary.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_AIToolset)

FWB_AIBuildReport UWB_AIToolset::BuildFieldPlayerAI()
{
	return UWB_AIBuilderLibrary::BuildFieldPlayerAI();
}

TArray<FWB_AIBotCard> UWB_AIToolset::GetAIBots()
{
	return UWB_AIInspectorLibrary::GetAIBots();
}

FWB_AIDecisionSnapshot UWB_AIToolset::GetAIBotSnapshot(const FString& BotName)
{
	return UWB_AIInspectorLibrary::GetAIBotSnapshot(BotName);
}

FWB_AIBotLogReport UWB_AIToolset::GetAIBotLog(const FString& BotName)
{
	FWB_AIBotLogReport Report;
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = Debug ? Debug->FindBotByName(BotName) : nullptr;
	if (!Bot)
	{
		Report.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, Debug ? FString::Printf(TEXT("No bot named %s."), *BotName) : FString(TEXT("No PIE running: start PIE first.")));
		return Report;
	}
	Report.Log = Debug->ExportBotLogMarkdown(Bot);
	Report.Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("Decision log of %s."), *Debug->GetBotDisplayName(Bot)));
	return Report;
}

FWB_ToolResult UWB_AIToolset::GiveObjectToAIBot(const FString& BotName, const FString& Context, int32 SizeRank)
{
	UWB_AIDebugSubsystem* Debug = UWB_AIInspectorLibrary::GetPIEDebug();
	AController* Bot = Debug ? Debug->FindBotByName(BotName) : nullptr;
	if (!Bot)
	{
		return FWB_ToolResult::Make(EWB_ToolsStatus::Error, Debug ? FString::Printf(TEXT("No bot named %s."), *BotName) : FString(TEXT("No PIE running: start PIE first.")));
	}
	const int64 Value = Context.IsEmpty() ? 0 : StaticEnum<EWB_ThrowContext>()->GetValueByNameString(Context);
	if (Value == INDEX_NONE)
	{
		return FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("Unknown context %s (None, ClearPath, Sentinel, DefenseHarass, ScoutHarass)."), *Context));
	}
	const AActor* Object = Debug->GiveObjectToBot(Bot, static_cast<EWB_ThrowContext>(Value), SizeRank);
	if (!Object)
	{
		return FWB_ToolResult::Make(EWB_ToolsStatus::Error, FString::Printf(TEXT("No object given to %s (reason in the log of the bot)."), *Debug->GetBotDisplayName(Bot)));
	}
	FWB_ToolResult Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("%s given to %s."), *Object->GetName(), *Debug->GetBotDisplayName(Bot)));
	Result.AddSuccess(Object->GetName(), FSoftObjectPath(Object));
	return Result;
}

FWB_ToolResult UWB_AIToolset::SetAIInspectorCamera(const FString& Camera, int32 Orthographic, bool bResetFraming)
{
	return UWB_AIInspectorLibrary::SetCamera(Camera, Orthographic, bResetFraming);
}

FWB_ToolResult UWB_AIToolset::SelectAIBot(const FString& BotName)
{
	return UWB_AIInspectorLibrary::SelectBot(BotName);
}

FWB_ToolResult UWB_AIToolset::SetAIGate(const FString& Tag, const FString& Mode, const FString& Scope, const FString& BotName, int32 TeamIndex, float Value)
{
	return UWB_AIInspectorLibrary::SetGate(Tag, Mode, Scope, BotName, TeamIndex, Value);
}

FWB_ToolResult UWB_AIToolset::ResetAIGates()
{
	return UWB_AIInspectorLibrary::ResetAll();
}

FWB_ToolResult UWB_AIToolset::SetAIBotPaused(const FString& Bots, bool bPaused)
{
	return UWB_AIInspectorLibrary::SetPaused(Bots, bPaused);
}

FWB_ToolResult UWB_AIToolset::StepAIBot(const FString& Bots)
{
	return UWB_AIInspectorLibrary::Step(Bots);
}

FWB_ToolResult UWB_AIToolset::SetAISolo(const FString& BotName)
{
	return UWB_AIInspectorLibrary::SetSolo(BotName);
}

FWB_ToolResult UWB_AIToolset::SetAIBotMuted(const FString& BotName, bool bMuted)
{
	return UWB_AIInspectorLibrary::SetMuted(BotName, bMuted);
}

FWB_ToolResult UWB_AIToolset::SetAIDebugLayer(const FString& Layer, bool bOn, int32 ForAllBots)
{
	return UWB_AIInspectorLibrary::SetLayer(Layer, bOn, ForAllBots);
}

FWB_ToolResult UWB_AIToolset::SetAILabels(const FString& Mode)
{
	return UWB_AIInspectorLibrary::SetLabels(Mode);
}

FWB_ToolResult UWB_AIToolset::SetOverheadChannel(const FString& Channel, bool bHidden)
{
	return UWB_AIInspectorLibrary::SetOverheadChannel(Channel, bHidden);
}

FWB_ToolResult UWB_AIToolset::TriggerAIEvent(const FString& Event, const FString& BotName, FVector Point)
{
	return UWB_AIInspectorLibrary::TriggerEvent(Event, BotName, Point);
}

FWB_ToolResult UWB_AIToolset::SetAISeed(int32 Seed)
{
	return UWB_AIInspectorLibrary::SetSeed(Seed);
}

FWB_ToolResult UWB_AIToolset::SaveAIDebugPreset(const FString& Name)
{
	return UWB_AIInspectorLibrary::SavePreset(Name);
}

FWB_ToolResult UWB_AIToolset::ApplyAIDebugPreset(const FString& Name)
{
	return UWB_AIInspectorLibrary::ApplyPreset(Name);
}

FWB_ToolResult UWB_AIToolset::GetAIDebugSettings()
{
	if (!UWB_AIInspectorLibrary::GetPIEDebug())
	{
		return FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("No PIE running: start PIE first."));
	}
	const TArray<FString> Settings = UWB_AIInspectorLibrary::GetActiveDebugSettings();
	const TArray<FString> Presets = UWB_AIInspectorLibrary::GetPresetNames();
	FWB_ToolResult Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("%d active setting(s). Presets: %s."), Settings.Num(),
		Presets.IsEmpty() ? TEXT("none") : *FString::Join(Presets, TEXT(", "))));
	for (const FString& Setting : Settings)
	{
		Result.AddInfo(Setting);
	}
	return Result;
}

FWB_ToolResult UWB_AIToolset::SetGameSpeed(float Speed)
{
	UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
	if (!World)
	{
		return FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("No PIE running: start PIE first."));
	}
	const float Applied = Speed < 0.f ? UWB_GameSpeedLibrary::GetGameSpeed(World) : UWB_GameSpeedLibrary::SetGameSpeed(World, Speed);
	return FWB_ToolResult::Make(EWB_ToolsStatus::Success, FString::Printf(TEXT("Game speed %.2f."), Applied));
}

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

FString UWB_AIToolset::GetAIBotLog(const FString& BotName)
{
	return UWB_AIInspectorLibrary::GetAIBotLog(BotName);
}

FString UWB_AIToolset::GiveObjectToAIBot(const FString& BotName, const FString& Context, int32 SizeRank)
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

FString UWB_AIToolset::SetAIInspectorCamera(const FString& Camera, int32 Orthographic, bool bResetFraming)
{
	return UWB_AIInspectorLibrary::SetCamera(Camera, Orthographic, bResetFraming);
}

FString UWB_AIToolset::SelectAIBot(const FString& BotName)
{
	return UWB_AIInspectorLibrary::SelectBot(BotName);
}

FString UWB_AIToolset::SetAIGate(const FString& Tag, const FString& Mode, const FString& Scope, const FString& BotName, int32 TeamIndex, float Value)
{
	return UWB_AIInspectorLibrary::SetGate(Tag, Mode, Scope, BotName, TeamIndex, Value);
}

FString UWB_AIToolset::ResetAIGates()
{
	return UWB_AIInspectorLibrary::ResetAll();
}

FString UWB_AIToolset::SetAIBotPaused(const FString& Bots, bool bPaused)
{
	return UWB_AIInspectorLibrary::SetPaused(Bots, bPaused);
}

FString UWB_AIToolset::StepAIBot(const FString& Bots)
{
	return UWB_AIInspectorLibrary::Step(Bots);
}

FString UWB_AIToolset::SetAISolo(const FString& BotName)
{
	return UWB_AIInspectorLibrary::SetSolo(BotName);
}

FString UWB_AIToolset::SetAIBotMuted(const FString& BotName, bool bMuted)
{
	return UWB_AIInspectorLibrary::SetMuted(BotName, bMuted);
}

FString UWB_AIToolset::SetAIDebugLayer(const FString& Layer, bool bOn, int32 ForAllBots)
{
	return UWB_AIInspectorLibrary::SetLayer(Layer, bOn, ForAllBots);
}

FString UWB_AIToolset::SetAILabels(const FString& Mode)
{
	return UWB_AIInspectorLibrary::SetLabels(Mode);
}

FString UWB_AIToolset::SetOverheadChannel(const FString& Channel, bool bHidden)
{
	return UWB_AIInspectorLibrary::SetOverheadChannel(Channel, bHidden);
}

FString UWB_AIToolset::TriggerAIEvent(const FString& Event, const FString& BotName, FVector Point)
{
	return UWB_AIInspectorLibrary::TriggerEvent(Event, BotName, Point);
}

FString UWB_AIToolset::SetAISeed(int32 Seed)
{
	return UWB_AIInspectorLibrary::SetSeed(Seed);
}

FString UWB_AIToolset::SaveAIDebugPreset(const FString& Name)
{
	return UWB_AIInspectorLibrary::SavePreset(Name);
}

FString UWB_AIToolset::ApplyAIDebugPreset(const FString& Name)
{
	return UWB_AIInspectorLibrary::ApplyPreset(Name);
}

FString UWB_AIToolset::GetAIDebugSettings()
{
	const TArray<FString> Settings = UWB_AIInspectorLibrary::GetActiveDebugSettings();
	return FString::Printf(TEXT("Active settings (%d):\n%s\nPresets: %s"), Settings.Num(), *FString::Join(Settings, TEXT("\n")),
		*FString::Join(UWB_AIInspectorLibrary::GetPresetNames(), TEXT(", ")));
}

FString UWB_AIToolset::SetGameSpeed(float Speed)
{
	UWorld* World = UWB_AIInspectorLibrary::GetPIEWorld();
	if (!World)
	{
		return TEXT("No PIE running: start PIE first.");
	}
	const float Applied = Speed < 0.f ? UWB_GameSpeedLibrary::GetGameSpeed(World) : UWB_GameSpeedLibrary::SetGameSpeed(World, Speed);
	return FString::Printf(TEXT("Game speed %.2f."), Applied);
}

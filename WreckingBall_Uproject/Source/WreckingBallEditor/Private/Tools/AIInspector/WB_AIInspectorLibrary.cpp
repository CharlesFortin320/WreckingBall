// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/AIInspector/WB_AIInspectorLibrary.h"

#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "Editor.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Match/Format/WB_MatchFormatData.h"
#include "Match/Roster/WB_TeamRosterComponent.h"
#include "Match/WB_TeamLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_AIInspectorLibrary)

UWorld* UWB_AIInspectorLibrary::GetPIEWorld()
{
	if (!GEditor)
	{
		return nullptr;
	}
	// The first PIE client: the panel reads one world (several local clients share the same match).
	for (const FWorldContext& Context : GEditor->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::PIE && Context.World())
		{
			return Context.World();
		}
	}
	return nullptr;
}

UWB_AIDebugSubsystem* UWB_AIInspectorLibrary::GetPIEDebug()
{
	UWorld* World = GetPIEWorld();
	return World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
}

TArray<FWB_AIBotCard> UWB_AIInspectorLibrary::GetAIBots()
{
	TArray<FWB_AIBotCard> Cards;
	if (UWB_AIDebugSubsystem* Debug = GetPIEDebug())
	{
		for (AController* Bot : Debug->GetFieldBots(-1))
		{
			Cards.Add(Debug->GetBotCard(Bot));
		}
	}
	return Cards;
}

TArray<FWB_AIInspectorGoalkeeper> UWB_AIInspectorLibrary::GetGoalkeepers()
{
	TArray<FWB_AIInspectorGoalkeeper> Result;
	UWorld* World = GetPIEWorld();
	const UWB_TeamRosterComponent* Roster = World ? UWB_TeamRosterComponent::GetTeamRoster(World) : nullptr;
	if (!Roster)
	{
		return Result;
	}
	for (int32 Team = 0; Team < 2; ++Team)
	{
		if (APawn* Goalkeeper = Roster->GetGoalkeeperOfTeam(Team))
		{
			FWB_AIInspectorGoalkeeper& Entry = Result.AddDefaulted_GetRef();
			Entry.Pawn = Goalkeeper;
			Entry.TeamIndex = Team;
			Entry.bHuman = UWB_TeamLibrary::IsHumanControlled(Goalkeeper);
		}
	}
	return Result;
}

AController* UWB_AIInspectorLibrary::FindBot(const FString& BotName)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	return Debug ? Debug->FindBotByName(BotName) : nullptr;
}

FWB_AIDecisionSnapshot UWB_AIInspectorLibrary::GetAIBotSnapshot(const FString& BotName)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	AController* Bot = Debug ? Debug->FindBotByName(BotName) : nullptr;
	return Bot ? Debug->GetBotSnapshot(Bot) : FWB_AIDecisionSnapshot();
}

FString UWB_AIInspectorLibrary::GetAIBotLog(const FString& BotName)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	AController* Bot = Debug ? Debug->FindBotByName(BotName) : nullptr;
	return Bot ? Debug->ExportBotLogMarkdown(Bot) : FString();
}

FString UWB_AIInspectorLibrary::GetSessionText()
{
	UWorld* World = GetPIEWorld();
	if (!World)
	{
		return FString();
	}
	FString Format = TEXT("-");
	if (const UWB_TeamRosterComponent* Roster = UWB_TeamRosterComponent::GetTeamRoster(World))
	{
		if (const UWB_MatchFormatData* FormatData = Roster->GetMatchFormat())
		{
			Format = FormatData->FormatName.IsEmpty() ? FormatData->GetName() : FormatData->FormatName.ToString();
		}
	}
	const double Seconds = World->GetTimeSeconds();
	const int32 Minutes = FMath::FloorToInt(Seconds / 60.0);
	return FString::Printf(TEXT("PIE | %s | %s | %02d:%02d"), *World->GetMapName().Replace(*World->StreamingLevelsPrefix, TEXT("")), *Format,
		Minutes, FMath::FloorToInt(Seconds) % 60);
}

// ---- Listener ----

void UWB_AIInspectorListener::Bind(UWB_AIDebugSubsystem* Debug)
{
	if (Bound.Get() == Debug)
	{
		return;
	}
	Unbind();
	if (!Debug)
	{
		return;
	}
	Bound = Debug;
	Debug->OnDecisionChanged.AddDynamic(this, &UWB_AIInspectorListener::HandleDecision);
	Debug->OnLogEntryAdded.AddDynamic(this, &UWB_AIInspectorListener::HandleLog);
	Debug->OnBotPauseChanged.AddDynamic(this, &UWB_AIInspectorListener::HandlePause);
	Debug->OnGateChanged.AddDynamic(this, &UWB_AIInspectorListener::HandleGate);
	Debug->OnBotsChanged.AddDynamic(this, &UWB_AIInspectorListener::HandleBots);
}

void UWB_AIInspectorListener::Unbind()
{
	if (UWB_AIDebugSubsystem* Debug = Bound.Get())
	{
		Debug->OnDecisionChanged.RemoveAll(this);
		Debug->OnLogEntryAdded.RemoveAll(this);
		Debug->OnBotPauseChanged.RemoveAll(this);
		Debug->OnGateChanged.RemoveAll(this);
		Debug->OnBotsChanged.RemoveAll(this);
	}
	Bound.Reset();
}

void UWB_AIInspectorListener::HandleDecision(AController* Bot)
{
	if (OnChanged)
	{
		OnChanged();
	}
}

void UWB_AIInspectorListener::HandleLog(AController* Bot, const FWB_AILogEntry& Entry)
{
	if (OnChanged)
	{
		OnChanged();
	}
}

void UWB_AIInspectorListener::HandlePause(AController* Bot, bool bPaused)
{
	if (OnChanged)
	{
		OnChanged();
	}
}

void UWB_AIInspectorListener::HandleGate(FGameplayTag Tag)
{
	if (OnChanged)
	{
		OnChanged();
	}
}

void UWB_AIInspectorListener::HandleBots()
{
	if (OnChanged)
	{
		OnChanged();
	}
}

// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/AIInspector/WB_AIInspectorLibrary.h"

#include "AI/Debug/WB_AIDebugPreset.h"
#include "Tools/WB_ToolsStyleProfile.h"
#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "Debug/WB_DebugTextSubsystem.h"
#include "Debug/WB_GameSpeedLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Tools/WB_ToolsSettings.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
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
	UWB_AIDebugSubsystem* Debug = World ? World->GetSubsystem<UWB_AIDebugSubsystem>() : nullptr;
	if (Debug && !Debug->GetStyle())
	{
		// The runtime features of the tools read the charter of the WB Tools settings (missing: they stay off and warn, see the subsystem).
		Debug->SetStyle(GetDefault<UWB_ToolsDeveloperSettings>()->ToolsStyle.LoadSynchronous());
	}
	return Debug;
}

namespace
{
	FDelegateHandle GPIEStartedHandle;

	template <typename TEnum>
	bool ParseEnum(const FString& Name, TEnum& OutValue)
	{
		const int64 Value = StaticEnum<TEnum>()->GetValueByNameString(Name);
		if (Value == INDEX_NONE)
		{
			return false;
		}
		OutValue = static_cast<TEnum>(Value);
		return true;
	}

	template <typename TEnum>
	FString EnumNames()
	{
		TArray<FString> Names;
		const UEnum* Enum = StaticEnum<TEnum>();
		for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
		{
			Names.Add(Enum->GetNameStringByIndex(Index));
		}
		return FString::Join(Names, TEXT(", "));
	}

	const TCHAR* NoPIE = TEXT("No PIE running: start PIE first.");

	FWB_ToolResult Done(const FString& Text)
	{
		return FWB_ToolResult::Make(EWB_ToolsStatus::Success, Text);
	}

	FWB_ToolResult Refused(const FString& Text)
	{
		return FWB_ToolResult::Make(EWB_ToolsStatus::Error, Text);
	}
}

void UWB_AIInspectorLibrary::RegisterPIEHook()
{
	GPIEStartedHandle = FEditorDelegates::PostPIEStarted.AddLambda([](bool)
	{
		GetPIEDebug();
		ApplyHiddenOverheadChannels();
		// The game speed of this developer (Editor Preferences > WB Tools): a new PIE world starts at 1.
		const float DefaultSpeed = GetDefault<UWB_ToolsUserSettings>()->DefaultGameSpeed;
		UWorld* World = GetPIEWorld();
		if (World && !FMath::IsNearlyEqual(DefaultSpeed, 1.f))
		{
			const float Applied = UWB_GameSpeedLibrary::SetGameSpeed(World, DefaultSpeed);
			UE_LOG(LogWBTools, Display, TEXT("[AI Inspector] Game speed %.2f (Editor Preferences > WB Tools > Default Game Speed)."), Applied);
		}
	});
}

void UWB_AIInspectorLibrary::UnregisterPIEHook()
{
	FEditorDelegates::PostPIEStarted.Remove(GPIEStartedHandle);
	GPIEStartedHandle.Reset();
}

TArray<FWB_AIBotCard> UWB_AIInspectorLibrary::GetAIBots()
{
	TArray<FWB_AIBotCard> Cards;
	if (UWB_AIDebugSubsystem* Debug = GetPIEDebug())
	{
		for (AController* Bot : Debug->GetDebugBots(-1))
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
		Minutes, static_cast<int32>(FMath::FloorToInt(Seconds) % 60));
}

// ---- Act ----

AController* UWB_AIInspectorLibrary::ResolveBot(UWB_AIDebugSubsystem* Debug, const FString& BotName)
{
	if (!Debug)
	{
		return nullptr;
	}
	return BotName.IsEmpty() ? Debug->GetSelectedBot() : Debug->FindBotByName(BotName);
}

TArray<AController*> UWB_AIInspectorLibrary::ResolveBots(UWB_AIDebugSubsystem* Debug, const FString& Bots)
{
	if (!Debug)
	{
		return {};
	}
	if (Bots.Equals(TEXT("all"), ESearchCase::IgnoreCase))
	{
		return Debug->GetDebugBots(-1);
	}
	if (Bots.StartsWith(TEXT("team"), ESearchCase::IgnoreCase))
	{
		return Debug->GetDebugBots(FCString::Atoi(*Bots.RightChop(4)));
	}
	AController* Bot = ResolveBot(Debug, Bots);
	return Bot ? TArray<AController*>{ Bot } : TArray<AController*>();
}

FWB_ToolResult UWB_AIInspectorLibrary::SetCamera(const FString& Camera, int32 Orthographic, bool bResetFraming)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	EWB_AIDebugCamera Mode;
	if (!ParseEnum(Camera, Mode))
	{
		return Refused(FString::Printf(TEXT("Unknown camera %s (%s)."), *Camera, *EnumNames<EWB_AIDebugCamera>()));
	}
	if (!Debug->SetDebugCamera(Mode))
	{
		return Refused(FString::Printf(TEXT("Camera %s refused (see the Output Log)."), *Camera));
	}
	if (Mode == EWB_AIDebugCamera::GodView)
	{
		if (Orthographic >= 0)
		{
			Debug->SetGodViewOrthographic(Orthographic != 0);
		}
		if (bResetFraming)
		{
			Debug->ResetGodViewFraming();
		}
	}
	return Done(FString::Printf(TEXT("Camera %s."), *Camera));
}

FWB_ToolResult UWB_AIInspectorLibrary::SelectBot(const FString& BotName)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	AController* Bot = Debug ? Debug->FindBotByName(BotName) : nullptr;
	if (!Bot)
	{
		return Refused(Debug ? FString::Printf(TEXT("No bot named %s."), *BotName) : FString(NoPIE));
	}
	Debug->SetSelectedBot(Bot);
	return Done(FString::Printf(TEXT("Selected %s."), *Debug->GetBotDisplayName(Bot)));
}

FWB_ToolResult UWB_AIInspectorLibrary::SetGate(const FString& Tag, const FString& Mode, const FString& Scope, const FString& BotName, int32 TeamIndex, float Value)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	const FGameplayTag GateTag = FGameplayTag::RequestGameplayTag(FName(*Tag), false);
	EWB_AIGateMode GateMode;
	EWB_AIGateScope GateScope;
	if (!GateTag.IsValid() || !GateTag.ToString().StartsWith(TEXT("AI.")))
	{
		return Refused(FString::Printf(TEXT("Unknown tag %s (AI.Branch.*, AI.Measure.*, AI.Draw.*, AI.Coord.*, AI.Keeper.*)."), *Tag));
	}
	if (!ParseEnum(Mode, GateMode) || !ParseEnum(Scope, GateScope))
	{
		return Refused(FString::Printf(TEXT("Mode: %s. Scope: %s."), *EnumNames<EWB_AIGateMode>(), *EnumNames<EWB_AIGateScope>()));
	}
	AController* Bot = GateScope == EWB_AIGateScope::Bot ? ResolveBot(Debug, BotName) : nullptr;
	if (GateScope == EWB_AIGateScope::Bot && !Bot)
	{
		return Refused(TEXT("Scope Bot: no bot of that name and no bot selected."));
	}
	Debug->SetGate(GateTag, GateMode, GateScope, Bot, TeamIndex, Value, FMath::RoundToInt(Value));
	return Done(FString::Printf(TEXT("%s: %s (%s)."), *Tag, *Mode, Bot ? *Debug->GetBotDisplayName(Bot) : *Scope));
}

FWB_ToolResult UWB_AIInspectorLibrary::ResetAll()
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	Debug->ResetAllDebugSettings();
	return Done(TEXT("Every debug setting back to Auto."));
}

FWB_ToolResult UWB_AIInspectorLibrary::SetPaused(const FString& Bots, bool bPaused)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	const TArray<AController*> Targets = ResolveBots(Debug, Bots);
	for (AController* Bot : Targets)
	{
		Debug->SetBotPaused(Bot, bPaused);
	}
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	if (Targets.IsEmpty())
	{
		return Refused(FString::Printf(TEXT("No bot matches %s (a bot name, team0, team1 or all)."), *Bots));
	}
	return Done(FString::Printf(TEXT("%s %d bot(s)."), bPaused ? TEXT("Paused") : TEXT("Resumed"), Targets.Num()));
}

FWB_ToolResult UWB_AIInspectorLibrary::Step(const FString& Bots)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	int32 Count = 0;
	for (AController* Bot : ResolveBots(Debug, Bots))
	{
		if (Debug->IsBotPaused(Bot))
		{
			Debug->StepBot(Bot);
			++Count;
		}
	}
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	return Count > 0 ? Done(FString::Printf(TEXT("Step: %d paused bot(s) take one decision."), Count))
		: Refused(FString::Printf(TEXT("Step: no paused bot in %s (pause them first)."), *Bots));
}

FWB_ToolResult UWB_AIInspectorLibrary::SetSolo(const FString& BotName)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	AController* Bot = BotName.IsEmpty() ? nullptr : Debug->FindBotByName(BotName);
	if (!BotName.IsEmpty() && !Bot)
	{
		return Refused(FString::Printf(TEXT("No bot named %s."), *BotName));
	}
	Debug->SetSolo(Bot);
	return Done(Bot ? FString::Printf(TEXT("Solo %s."), *Debug->GetBotDisplayName(Bot)) : FString(TEXT("Solo off.")));
}

FWB_ToolResult UWB_AIInspectorLibrary::SetMuted(const FString& BotName, bool bMuted)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	AController* Bot = ResolveBot(Debug, BotName);
	if (!Bot)
	{
		return Refused(Debug ? FString::Printf(TEXT("No bot named %s."), *BotName) : FString(NoPIE));
	}
	Debug->SetBotMuted(Bot, bMuted);
	return Done(FString::Printf(TEXT("%s %s."), *Debug->GetBotDisplayName(Bot), bMuted ? TEXT("muted") : TEXT("unmuted")));
}

FWB_ToolResult UWB_AIInspectorLibrary::SetLayer(const FString& Layer, bool bOn, int32 ForAllBots)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	EWB_AIDebugLayer Value;
	if (!ParseEnum(Layer, Value))
	{
		return Refused(FString::Printf(TEXT("Unknown layer %s (%s)."), *Layer, *EnumNames<EWB_AIDebugLayer>()));
	}
	if (ForAllBots >= 0)
	{
		Debug->SetLayersForAllBots(ForAllBots != 0);
	}
	Debug->SetLayer(Value, bOn);
	return Done(FString::Printf(TEXT("Layer %s %s (%s)."), *Layer, bOn ? TEXT("on") : TEXT("off"), Debug->AreLayersForAllBots() ? TEXT("every bot") : TEXT("selected bot")));
}

FWB_ToolResult UWB_AIInspectorLibrary::SetLabels(const FString& Mode)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	EWB_AILabelMode Value;
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	if (!ParseEnum(Mode, Value))
	{
		return Refused(FString::Printf(TEXT("Labels: %s."), *EnumNames<EWB_AILabelMode>()));
	}
	Debug->SetLabelMode(Value);
	return Done(FString::Printf(TEXT("Labels %s."), *Mode));
}

FWB_ToolResult UWB_AIInspectorLibrary::SetOverheadChannel(const FString& Channel, bool bHidden)
{
	TArray<FGameplayTag> Channels;
	if (Channel.Equals(TEXT("all"), ESearchCase::IgnoreCase))
	{
		Channels = UWB_DebugTextSubsystem::GetOverheadChannels();
	}
	else
	{
		const FString Name = Channel.StartsWith(TEXT("Debug.Overhead.")) ? Channel : TEXT("Debug.Overhead.") + Channel;
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*Name), false);
		if (!Tag.IsValid())
		{
			TArray<FString> Names;
			for (const FGameplayTag& Known : UWB_DebugTextSubsystem::GetOverheadChannels())
			{
				Names.Add(Known.ToString().RightChop(15));
			}
			return Refused(FString::Printf(TEXT("Unknown channel %s (%s, or all)."), *Channel, *FString::Join(Names, TEXT(", "))));
		}
		Channels.Add(Tag);
	}
	// Kept for this user: every next Play hides the same channels.
	UWB_ToolsUserSettings* UserSettings = GetMutableDefault<UWB_ToolsUserSettings>();
	for (const FGameplayTag& Tag : Channels)
	{
		if (bHidden)
		{
			UserSettings->HiddenOverheadChannels.AddTag(Tag);
		}
		else
		{
			UserSettings->HiddenOverheadChannels.RemoveTag(Tag);
		}
	}
	UserSettings->SaveConfig();
	ApplyHiddenOverheadChannels();
	return Done(FString::Printf(TEXT("Overhead %s %s%s."), *Channel, bHidden ? TEXT("hidden") : TEXT("shown"), GetPIEWorld() ? TEXT("") : TEXT(" (from the next Play)")));
}

void UWB_AIInspectorLibrary::ApplyHiddenOverheadChannels()
{
	if (UWorld* World = GetPIEWorld())
	{
		UWB_DebugTextSubsystem::SetHiddenOverheadChannels(World, GetDefault<UWB_ToolsUserSettings>()->HiddenOverheadChannels);
	}
}

FWB_ToolResult UWB_AIInspectorLibrary::TriggerEvent(const FString& Event, const FString& BotName, FVector Point)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	EWB_AIDebugEvent Value;
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	if (!ParseEnum(Event, Value))
	{
		return Refused(FString::Printf(TEXT("Unknown event %s (%s)."), *Event, *EnumNames<EWB_AIDebugEvent>()));
	}
	FString Message;
	const bool bDone = Debug->TriggerEvent(Value, ResolveBot(Debug, BotName), Point, Message);
	return bDone ? Done(Message) : Refused(Message);
}

FWB_ToolResult UWB_AIInspectorLibrary::SetSeed(int32 Seed)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	Debug->SetSeed(Seed);
	return Done(FString::Printf(TEXT("Seed of the draws: %d."), Seed));
}

namespace
{
	FString PresetFolder()
	{
		return GetDefault<UWB_ToolsDeveloperSettings>()->AIDebugPresetFolder.Path;
	}

	FString PresetAssetName(const FString& Name)
	{
		const FString Clean = FPaths::MakeValidFileName(Name.TrimStartAndEnd()).Replace(TEXT(" "), TEXT("_"));
		return Clean.StartsWith(TEXT("DA_AIDebugPreset_")) ? Clean : TEXT("DA_AIDebugPreset_") + Clean;
	}

	TArray<FAssetData> FindPresets()
	{
		TArray<FAssetData> Assets;
		const FString Folder = PresetFolder();
		if (!Folder.IsEmpty())
		{
			IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
			FARFilter Filter;
			Filter.PackagePaths.Add(FName(*Folder));
			Filter.ClassPaths.Add(UWB_AIDebugPreset::StaticClass()->GetClassPathName());
			Filter.bRecursivePaths = true;
			Registry.GetAssets(Filter, Assets);
		}
		return Assets;
	}
}

FWB_ToolResult UWB_AIInspectorLibrary::SavePreset(const FString& Name)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	const FString Folder = PresetFolder();
	if (Folder.IsEmpty() || Name.TrimStartAndEnd().IsEmpty())
	{
		return Refused(TEXT("No preset saved: set AI Debug Preset Folder in Project Settings > Editor > WB Tools, and give a name."));
	}
	const FString AssetName = PresetAssetName(Name);
	const FString PackageName = Folder / AssetName;
	UPackage* Package = CreatePackage(*PackageName);
	Package->FullyLoad();
	UWB_AIDebugPreset* Preset = FindObject<UWB_AIDebugPreset>(Package, *AssetName);
	const bool bNew = Preset == nullptr;
	if (bNew)
	{
		Preset = NewObject<UWB_AIDebugPreset>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
		FAssetRegistryModule::AssetCreated(Preset);
	}
	Debug->CaptureToPreset(Preset);
	Preset->MarkPackageDirty();
	// Saved directly: the editor asset library refuses to save during PIE.
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	Args.Error = GError;
	const FString FileName = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	if (!UPackage::SavePackage(Package, Preset, *FileName, Args))
	{
		return Refused(FString::Printf(TEXT("Preset %s could not be saved (see the Output Log)."), *AssetName));
	}
	FWB_ToolResult Result = Done(FString::Printf(TEXT("Preset %s %s (%d switches)."), *AssetName, bNew ? TEXT("created") : TEXT("updated"), Preset->Gates.Num()));
	Result.AddSuccess(PackageName, FSoftObjectPath(Preset));
	return Result;
}

FWB_ToolResult UWB_AIInspectorLibrary::ApplyPreset(const FString& Name)
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	if (!Debug)
	{
		return Refused(NoPIE);
	}
	const FString AssetName = PresetAssetName(Name);
	for (const FAssetData& Asset : FindPresets())
	{
		if (Asset.AssetName.ToString().Equals(AssetName, ESearchCase::IgnoreCase))
		{
			if (const UWB_AIDebugPreset* Preset = Cast<UWB_AIDebugPreset>(Asset.GetAsset()))
			{
				Debug->ApplyPreset(Preset);
				return Done(FString::Printf(TEXT("Preset %s applied."), *AssetName));
			}
		}
	}
	return Refused(FString::Printf(TEXT("No preset %s in %s."), *AssetName, *PresetFolder()));
}

TArray<FString> UWB_AIInspectorLibrary::GetPresetNames()
{
	TArray<FString> Names;
	for (const FAssetData& Asset : FindPresets())
	{
		Names.Add(Asset.AssetName.ToString().Replace(TEXT("DA_AIDebugPreset_"), TEXT("")));
	}
	Names.Sort();
	return Names;
}

TArray<FString> UWB_AIInspectorLibrary::GetActiveDebugSettings()
{
	UWB_AIDebugSubsystem* Debug = GetPIEDebug();
	return Debug ? Debug->GetActiveDebugSettings() : TArray<FString>();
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
	Debug->OnSelectionChanged.AddDynamic(this, &UWB_AIInspectorListener::HandleSelection);
	Debug->OnDisplayChanged.AddDynamic(this, &UWB_AIInspectorListener::HandleDisplay);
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
		Debug->OnSelectionChanged.RemoveAll(this);
		Debug->OnDisplayChanged.RemoveAll(this);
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

void UWB_AIInspectorListener::HandleSelection(AController* Bot)
{
	if (OnChanged)
	{
		OnChanged();
	}
}

void UWB_AIInspectorListener::HandleDisplay()
{
	if (OnChanged)
	{
		OnChanged();
	}
}

// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Gym/WB_GymSelectorLibrary.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "FileHelpers.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Internationalization/Regex.h"
#include "Misc/PackageName.h"
#include "Gym/WB_GymDefinition.h"
#include "Gym/WB_GymSettings.h"
#include "Gym/WB_GymTags.h"
#include "AI/WB_SoccerAITags.h"
#include "Match/Format/WB_MatchFormatData.h"
#include "Match/Roster/WB_TeamSpawnPoint.h"
#include "Match/WB_MatchPlaceTags.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/SortLevel/WB_SortLevelLibrary.h"
#include "Tools/WB_ToolsSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_GymSelectorLibrary)

#define LOCTEXT_NAMESPACE "WBGymSelector"

namespace WBGymSelector
{
	/** Compares two names with their numbers as numbers ("Gym 2" < "Gym 10"), case ignored. */
	int32 NaturalCompare(const FString& A, const FString& B)
	{
		int32 i = 0;
		int32 j = 0;
		while (i < A.Len() && j < B.Len())
		{
			if (FChar::IsDigit(A[i]) && FChar::IsDigit(B[j]))
			{
				int64 NumberA = 0;
				int64 NumberB = 0;
				while (i < A.Len() && FChar::IsDigit(A[i])) { NumberA = NumberA * 10 + (A[i++] - TEXT('0')); }
				while (j < B.Len() && FChar::IsDigit(B[j])) { NumberB = NumberB * 10 + (B[j++] - TEXT('0')); }
				if (NumberA != NumberB)
				{
					return NumberA < NumberB ? -1 : 1;
				}
				continue;
			}
			const TCHAR CharA = FChar::ToLower(A[i++]);
			const TCHAR CharB = FChar::ToLower(B[j++]);
			if (CharA != CharB)
			{
				return CharA < CharB ? -1 : 1;
			}
		}
		return (A.Len() - i) - (B.Len() - j);
	}

	UClass* GetGymGameModeClass()
	{
		return GetDefault<UWB_ToolsDeveloperSettings>()->GymGameMode.LoadSynchronous();
	}

	bool IsGymGameMode(const UWorld* World)
	{
		const AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
		const UClass* GymClass = GetGymGameModeClass();
		return WorldSettings && GymClass && WorldSettings->DefaultGameMode && WorldSettings->DefaultGameMode->IsChildOf(GymClass);
	}

	/** First BP_GymSettings of the world (persistent level and loaded sub-levels). Warns when there are several. */
	AWB_GymSettings* FindGymSettings(UWorld* World, FWB_ToolResult& Result)
	{
		TArray<AWB_GymSettings*> Found;
		for (TActorIterator<AWB_GymSettings> It(World); It; ++It)
		{
			Found.Add(*It);
		}
		if (Found.Num() > 1)
		{
			for (int32 Index = 1; Index < Found.Num(); ++Index)
			{
				Result.AddWarning(FString::Printf(TEXT("%d BP_GymSettings in the map: %s is used, delete %s."), Found.Num(), *Found[0]->GetActorLabel(), *Found[Index]->GetActorLabel()),
					FSoftObjectPath(Found[Index]));
			}
		}
		return Found.Num() > 0 ? Found[0] : nullptr;
	}

	/** Creates BP_GymSettings in the persistent level, in the folder that the Sort Level rules give it. */
	AWB_GymSettings* CreateGymSettings(UWorld* World, UClass* SettingsClass, FWB_ToolResult& Result)
	{
		FActorSpawnParameters Params;
		Params.OverrideLevel = World->PersistentLevel;
		AWB_GymSettings* Settings = World->SpawnActor<AWB_GymSettings>(SettingsClass, FTransform::Identity, Params);
		if (!Settings)
		{
			Result.AddError(TEXT("BP_GymSettings could not be created in the persistent level."));
			return nullptr;
		}
		Settings->SetActorLabel(TEXT("GymSettings"));
		const FName Folder = UWB_SortLevelLibrary::FindFolderForClass(UWB_SortLevelLibrary::LoadRules(), SettingsClass);
		if (Folder.IsNone())
		{
			Result.AddWarning(TEXT("No Sort Level rule for BP_GymSettings: it was created at the root of the Outliner."), FSoftObjectPath(Settings));
		}
		else
		{
			Settings->SetFolderPath(Folder);
		}
		Result.AddInfo(FString::Printf(TEXT("BP_GymSettings created in the persistent level of %s."), *FPackageName::GetShortName(World->GetOutermost()->GetName())), FSoftObjectPath(Settings));
		return Settings;
	}
}

FWB_GymModeState UWB_GymSelectorLibrary::GetGymModeState()
{
	using namespace WBGymSelector;

	FWB_GymModeState State;
	// Reading only: allowed during Play In Editor (the editor world is still the open map).
	UWorld* World = FWB_ToolsEditorUtils::GetEditorWorld(State.Result, TEXT("the gym mode of the map"), /*bAllowDuringPIE=*/true);
	if (!World)
	{
		State.Result.Summary = TEXT("No map open.");
		return State;
	}
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	if (!GetGymGameModeClass())
	{
		State.Result.AddWarning(TEXT("Gym GameMode is not set in Project Settings > Editor > WB Tools."));
	}

	State.MapName = World->GetOutermost()->GetName();
	State.bGymModeEnabled = IsGymGameMode(World);
	const AWorldSettings* WorldSettings = World->GetWorldSettings();
	State.GameModeOverride = WorldSettings && WorldSettings->DefaultGameMode ? WorldSettings->DefaultGameMode->GetName() : TEXT("None");
	State.GymSettings = FindGymSettings(World, State.Result);
	State.ActiveGym = State.GymSettings ? State.GymSettings->GymDefinition : nullptr;
	State.bPlayer1Camera = GetDefault<UWB_ToolsUserSettings>()->bPIEStartWithPlayer1Camera;

	if (State.bGymModeEnabled)
	{
		FString GymFolder = Settings->GymMapsFolder.Path;
		if (!GymFolder.IsEmpty() && !GymFolder.EndsWith(TEXT("/")))
		{
			GymFolder += TEXT("/");
		}
		if (GymFolder.IsEmpty())
		{
			State.Result.AddWarning(TEXT("Gym Maps Folder is not set in Project Settings > Editor > WB Tools."));
		}
		State.bShowCommitReminder = GymFolder.IsEmpty() || !State.MapName.StartsWith(GymFolder);
		if (!State.GymSettings)
		{
			State.Result.AddWarning(TEXT("Gym mode is on but the map has no BP_GymSettings: choose a gym to create it."));
		}
		else if (!State.ActiveGym)
		{
			State.Result.AddWarning(TEXT("No gym chosen: the gym director will keep the match rule (3 versus 3)."));
		}
		TActorIterator<AWB_TeamSpawnPoint> SpawnPoints(World);
		if (!SpawnPoints)
		{
			State.Result.AddWarning(TEXT("The map has no BP_TeamSpawnPoint: no character can appear."));
		}
		if (State.bShowCommitReminder)
		{
			State.Result.AddError(TEXT("This map is not a gym map: turn gym mode off before committing it."));
		}
	}
	State.Result.Summary = State.bGymModeEnabled
		? FString::Printf(TEXT("Gym mode on, gym %s."), State.ActiveGym ? *(State.ActiveGym->GymName.IsEmpty() ? State.ActiveGym->GetName() : State.ActiveGym->GymName.ToString()) : TEXT("none"))
		: FString(TEXT("Gym mode off."));
	if (State.Result.Status == EWB_ToolsStatus::Neutral)
	{
		State.Result.Status = State.bGymModeEnabled ? EWB_ToolsStatus::Active : EWB_ToolsStatus::Neutral;
	}
	return State;
}

TArray<UWB_GymDefinition*> UWB_GymSelectorLibrary::GetGymDefinitions()
{
	TArray<FAssetData> Assets;
	const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	Registry.GetAssetsByClass(UWB_GymDefinition::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses=*/true);

	TArray<UWB_GymDefinition*> Gyms;
	for (const FAssetData& Asset : Assets)
	{
		if (UWB_GymDefinition* Gym = Cast<UWB_GymDefinition>(Asset.GetAsset()))
		{
			Gyms.Add(Gym);
		}
	}
	// Natural order: "Gym 2" before "Gym 10".
	Gyms.Sort([](const UWB_GymDefinition& A, const UWB_GymDefinition& B)
	{
		const FString NameA = A.GymName.IsEmpty() ? A.GetName() : A.GymName.ToString();
		const FString NameB = B.GymName.IsEmpty() ? B.GetName() : B.GymName.ToString();
		const int32 Compare = WBGymSelector::NaturalCompare(NameA, NameB);
		return Compare != 0 ? Compare < 0 : WBGymSelector::NaturalCompare(A.GetName(), B.GetName()) < 0;
	});
	return Gyms;
}

FString UWB_GymSelectorLibrary::GetGymFormatName(const UWB_GymDefinition* Gym)
{
	const UWB_MatchFormatData* Format = Gym ? Gym->MatchFormat.Get() : nullptr;
	if (!Format)
	{
		return TEXT("Default format");
	}
	return Format->FormatName.IsEmpty() ? Format->GetName() : Format->FormatName.ToString();
}

FString UWB_GymSelectorLibrary::GetGymSummary(const UWB_GymDefinition* Gym)
{
	if (!Gym)
	{
		return FString();
	}
	int32 PerTeam[2] = { 0, 0 };
	int32 Humans = 0;
	bool bGoalkeeper[2] = { false, false };
	for (const FWB_RosterSlot& Slot : Gym->Slots)
	{
		if (Slot.Team < 0 || Slot.Team > 1)
		{
			continue;
		}
		++PerTeam[Slot.Team];
		Humans += Slot.ControlType.MatchesTagExact(WBTags::Gym_Control_Player) ? 1 : 0;
		bGoalkeeper[Slot.Team] |= Slot.Place.MatchesTagExact(WBTags::Match_Place_Goalkeeper) || Slot.ForcedRole.MatchesTagExact(WBTags::AI_ForcedRole_Goalkeeper);
	}
	auto TeamText = [&](int32 Team) { return FString::Printf(TEXT("%d%s"), PerTeam[Team], bGoalkeeper[Team] ? TEXT("") : TEXT(" (no GK)")); };
	TArray<FString> Parts;
	Parts.Add(FString::Printf(TEXT("%s v %s"), *TeamText(0), *TeamText(1)));
	Parts.Add(Humans == 0 ? FString(TEXT("bots only")) : FString::Printf(TEXT("%d player%s"), Humans, Humans > 1 ? TEXT("s") : TEXT("")));
	if (!Gym->bStartBotsOnPlay)
	{
		Parts.Add(TEXT("bots wait"));
	}
	if (!Gym->bDestructionEnabled)
	{
		Parts.Add(TEXT("no destruction"));
	}
	if (Gym->bTimerEnabled)
	{
		Parts.Add(TEXT("timer"));
	}
	return FString::Join(Parts, TEXT("  |  "));
}

bool UWB_GymSelectorLibrary::BrowseToAsset(UObject* Asset)
{
	if (!Asset || !GEditor)
	{
		return false;
	}
	GEditor->SyncBrowserToObjects(TArray<UObject*>{ Asset });
	return true;
}

bool UWB_GymSelectorLibrary::OpenAssetEditor(UObject* Asset)
{
	UAssetEditorSubsystem* AssetEditors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
	return Asset && AssetEditors && AssetEditors->OpenEditorForAsset(Asset);
}

FWB_GymModeState UWB_GymSelectorLibrary::SetGymModeEnabled(bool bEnabled, UWB_GymDefinition* Gym)
{
	using namespace WBGymSelector;

	// What the action did; the state read after it is appended (its problems stay visible).
	FWB_ToolResult Done;
	auto Finish = [&Done](const FString& Summary)
	{
		// The state of the action is its own messages only: a problem of the map (commit reminder...) is listed, it does not fail the action.
		const EWB_ToolsStatus ActionStatus = Done.Status == EWB_ToolsStatus::Neutral ? EWB_ToolsStatus::Success : Done.Status;
		FWB_GymModeState State = GetGymModeState();
		Done.Append(State.Result);
		Done.Summary = Summary;
		Done.Status = ActionStatus;
		State.Result = Done;
		FWB_ToolsEditorUtils::Report(WBToolIds::GymMode, State.Result);
		return State;
	};
	auto Fail = [&Done](const FString& Reason)
	{
		FWB_GymModeState State = GetGymModeState();
		Done.Append(State.Result);
		Done.Summary = Reason;
		Done.Status = EWB_ToolsStatus::Error;
		State.Result = Done;
		FWB_ToolsEditorUtils::Report(WBToolIds::GymMode, State.Result);
		return State;
	};

	UWorld* World = FWB_ToolsEditorUtils::GetEditorWorld(Done, TEXT("the gym mode of the map"));
	AWorldSettings* WorldSettings = World ? World->GetWorldSettings() : nullptr;
	if (!WorldSettings)
	{
		return Fail(TEXT("Gym mode cannot change now."));
	}

	const bool bWasEnabled = IsGymGameMode(World);
	const FString MapName = FPackageName::GetShortName(World->GetOutermost()->GetName());
	if (bEnabled)
	{
		UClass* GymClass = GetGymGameModeClass();
		UClass* SettingsClass = GetDefault<UWB_ToolsDeveloperSettings>()->GymSettingsClass.LoadSynchronous();
		if (!GymClass || !SettingsClass)
		{
			return Fail(TEXT("Gym GameMode or Gym Settings Class is not set in Project Settings > Editor > WB Tools: gym mode stays off."));
		}

		AWB_GymSettings* GymSettings = nullptr;
		{
			const FScopedToolTransaction Transaction(WBToolIds::GymMode, bWasEnabled ? LOCTEXT("ChooseGym", "Choose Gym") : LOCTEXT("GymModeOn", "Gym Mode On"));
			GymSettings = FindGymSettings(World, Done);
			if (!GymSettings)
			{
				GymSettings = CreateGymSettings(World, SettingsClass, Done);
			}
			if (GymSettings)
			{
				GymSettings->Modify();
				if (!bWasEnabled)
				{
					GymSettings->bHasGameModeBeforeGym = true;
					GymSettings->GameModeBeforeGym = TSoftClassPtr<AGameModeBase>(WorldSettings->DefaultGameMode.Get());
				}
				if (Gym)
				{
					GymSettings->GymDefinition = Gym;
				}
			}
			if (!bWasEnabled)
			{
				WorldSettings->Modify();
				WorldSettings->DefaultGameMode = GymClass;
			}
		}
		const FString GymName = GymSettings && GymSettings->GymDefinition ? GymSettings->GymDefinition->GetName() : FString(TEXT("none"));
		return Finish(bWasEnabled ? FString::Printf(TEXT("Gym %s chosen in %s: the next Play uses it."), *GymName, *MapName)
			: FString::Printf(TEXT("Gym mode on in %s, gym %s."), *MapName, *GymName));
	}
	if (!bWasEnabled)
	{
		return Finish(FString::Printf(TEXT("Gym mode already off in %s."), *MapName));
	}

	UClass* Restored = nullptr;
	{
		const FScopedToolTransaction Transaction(WBToolIds::GymMode, LOCTEXT("GymModeOff", "Gym Mode Off"));
		AWB_GymSettings* GymSettings = FindGymSettings(World, Done);
		if (GymSettings && GymSettings->bHasGameModeBeforeGym)
		{
			Restored = GymSettings->GameModeBeforeGym.LoadSynchronous();
			GymSettings->Modify();
			GymSettings->bHasGameModeBeforeGym = false;
		}
		else
		{
			Done.AddWarning(TEXT("The GameMode Override from before gym mode is unknown: it is set to None (project default GameMode)."));
		}
		WorldSettings->Modify();
		WorldSettings->DefaultGameMode = Restored;
	}
	return Finish(FString::Printf(TEXT("Gym mode off in %s, GameMode Override back to %s."), *MapName, Restored ? *Restored->GetName() : TEXT("None")));
}

FWB_GymModeState UWB_GymSelectorLibrary::SetActiveGym(UWB_GymDefinition* Gym)
{
	return SetGymModeEnabled(true, Gym);
}

FWB_GymModeState UWB_GymSelectorLibrary::SetPlayer1Camera(bool bPlayer1Camera)
{
	UWB_ToolsUserSettings* UserSettings = GetMutableDefault<UWB_ToolsUserSettings>();
	UserSettings->bPIEStartWithPlayer1Camera = bPlayer1Camera;
	UserSettings->SaveConfig();
	ApplyPlayer1CameraPreference();
	FWB_GymModeState State = GetGymModeState();
	FWB_ToolsEditorUtils::Report(WBToolIds::GymMode, FWB_ToolResult::Make(EWB_ToolsStatus::Success,
		FString::Printf(TEXT("Play In Editor starts with the %s camera (personal preference)."), bPlayer1Camera ? TEXT("Player 1") : TEXT("normal"))));
	return State;
}

void UWB_GymSelectorLibrary::ApplyPlayer1CameraPreference()
{
	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("WB.StartWithPlayer1Camera"));
	if (!CVar)
	{
		UE_LOG(LogWBTools, Warning, TEXT("[Gym Mode] Console variable WB.StartWithPlayer1Camera not found: the Camera Player 1 preference has no effect."));
		return;
	}
	CVar->Set(GetDefault<UWB_ToolsUserSettings>()->bPIEStartWithPlayer1Camera, ECVF_SetByCode);
}

TArray<FString> UWB_GymSelectorLibrary::GetLevelList()
{
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	if (Settings->LevelListInclude.IsEmpty())
	{
		UE_LOG(LogWBTools, Warning, TEXT("[Gym Mode] Level List Include is not set in Project Settings > Editor > WB Tools: every map is listed."));
	}
	if (Settings->OfficialLevelPattern.IsEmpty() || Settings->GymLevelPattern.IsEmpty())
	{
		UE_LOG(LogWBTools, Warning, TEXT("[Gym Mode] Official or Gym Level Pattern is not set in Project Settings > Editor > WB Tools: those maps are listed as Unsorted."));
	}

	TArray<FAssetData> Assets;
	const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	Registry.GetAssetsByClass(UWorld::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses=*/false);

	TArray<FString> Maps;
	for (const FAssetData& Asset : Assets)
	{
		const FString Name = Asset.AssetName.ToString();
		if (!Asset.PackagePath.ToString().StartsWith(TEXT("/Game"))
			|| (!Settings->LevelListInclude.IsEmpty() && !Name.Contains(Settings->LevelListInclude, ESearchCase::IgnoreCase))
			|| (!Settings->LevelListExclude.IsEmpty() && Name.Contains(Settings->LevelListExclude, ESearchCase::IgnoreCase)))
		{
			continue;
		}
		Maps.Add(Asset.PackageName.ToString());
	}
	Maps.Sort([](const FString& A, const FString& B)
	{
		const FString NameA = FPackageName::GetShortName(A);
		const FString NameB = FPackageName::GetShortName(B);
		const EWB_LevelCategory CategoryA = GetLevelCategoryOfPackage(A);
		const EWB_LevelCategory CategoryB = GetLevelCategoryOfPackage(B);
		return CategoryA != CategoryB ? CategoryA < CategoryB : NameA.Compare(NameB, ESearchCase::IgnoreCase) < 0;
	});
	return Maps;
}

EWB_LevelCategory UWB_GymSelectorLibrary::GetLevelCategoryOfPackage(const FString& MapPackage)
{
	const TSoftObjectPtr<UWorld>& Template = GetDefault<UWB_ToolsDeveloperSettings>()->LevelTemplate;
	if (!Template.IsNull())
	{
		const FString TemplateFolder = FPackageName::GetLongPackagePath(Template.ToSoftObjectPath().GetLongPackageName()) + TEXT("/");
		if (MapPackage.StartsWith(TemplateFolder))
		{
			return EWB_LevelCategory::Template;
		}
	}
	return GetLevelCategory(FPackageName::GetShortName(MapPackage));
}

EWB_LevelCategory UWB_GymSelectorLibrary::GetLevelCategory(const FString& MapName)
{
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	auto Matches = [&MapName](const FString& Pattern)
	{
		if (Pattern.IsEmpty())
		{
			return false;
		}
		FRegexMatcher Matcher(FRegexPattern(Pattern), MapName);
		return Matcher.FindNext();
	};
	if (Matches(Settings->OfficialLevelPattern))
	{
		return EWB_LevelCategory::Official;
	}
	if (Matches(Settings->GymLevelPattern))
	{
		return EWB_LevelCategory::Gym;
	}
	return EWB_LevelCategory::Unsorted;
}

TArray<FString> UWB_GymSelectorLibrary::GetSubLevels(const FString& MapPackage)
{
	const FString& Marker = GetDefault<UWB_ToolsDeveloperSettings>()->LevelListExclude;
	TArray<FName> Dependencies;
	const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	Registry.GetDependencies(FName(*MapPackage), Dependencies);

	TArray<FString> SubLevels;
	for (const FName& Dependency : Dependencies)
	{
		const FString Name = FPackageName::GetShortName(Dependency.ToString());
		if (!Marker.IsEmpty() && Name.Contains(Marker, ESearchCase::IgnoreCase))
		{
			SubLevels.AddUnique(Name);
		}
	}
	SubLevels.Sort();
	return SubLevels;
}

bool UWB_GymSelectorLibrary::BrowseToLevel(const FString& MapPackage)
{
	const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	Registry.GetAssetsByPackageName(FName(*MapPackage), Assets);
	if (Assets.Num() == 0 || !GEditor)
	{
		UE_LOG(LogWBTools, Warning, TEXT("[Gym Mode] Map '%s' not found in the Asset Registry."), *MapPackage);
		return false;
	}
	GEditor->SyncBrowserToObjects(Assets);
	return true;
}

bool UWB_GymSelectorLibrary::OpenLevel(const FString& MapPackage)
{
	if (!GEditor || GEditor->PlayWorld)
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::GymMode, FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("Stop Play In Editor before opening another map.")));
		return false;
	}
	// Save / Don't Save / Cancel on every unsaved map and asset. False: the user cancelled.
	if (!FEditorFileUtils::SaveDirtyPackages(/*bPromptUserToSave=*/true, /*bSaveMapPackages=*/true, /*bSaveContentPackages=*/true))
	{
		return false;
	}
	FString Filename;
	if (!FPackageName::TryConvertLongPackageNameToFilename(MapPackage, Filename, FPackageName::GetMapPackageExtension()))
	{
		UE_LOG(LogWBTools, Warning, TEXT("[Gym Mode] '%s' is not a map package."), *MapPackage);
		return false;
	}
	return FEditorFileUtils::LoadMap(Filename, /*LoadAsTemplate=*/false, /*bShowProgress=*/true);
}

#undef LOCTEXT_NAMESPACE

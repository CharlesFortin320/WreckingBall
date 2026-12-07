// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Menu/WB_ToolsMenu.h"

#include "Editor.h"
#include "EditorUtilitySubsystem.h"
#include "EditorUtilityWidgetBlueprint.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "ToolMenus.h"
#include "Tools/Framework/WB_ToolRegistry.h"
#include "Tools/Menu/WB_ToolsMenuData.h"
#include "Tools/WB_ToolsSettings.h"
#include "Widgets/Docking/SDockTab.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBToolsMenu, Log, All);

#define LOCTEXT_NAMESPACE "WBToolsMenu"

namespace WBToolsMenu
{
	const FName OwnerName(TEXT("WreckingBallEditor.WBTools"));
	FDelegateHandle StartupHandle;

	void RunEntry(const FWB_ToolsMenuEntry& Entry)
	{
		if (Entry.Action == EWB_ToolsMenuAction::EditorUtilityWidget)
		{
			UEditorUtilityWidgetBlueprint* Widget = Entry.Widget.LoadSynchronous();
			UEditorUtilitySubsystem* Subsystem = GEditor ? GEditor->GetEditorSubsystem<UEditorUtilitySubsystem>() : nullptr;
			if (!Widget || !Subsystem)
			{
				UE_LOG(LogWBToolsMenu, Warning, TEXT("WB Tools entry '%s': no Editor Utility Widget set in DA_WBToolsMenu."), *Entry.Label.ToString());
				return;
			}
			Subsystem->SpawnAndRegisterTab(Widget);
			return;
		}

		const FString Script = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Entry.PythonScript.FilePath);
		if (Entry.PythonScript.FilePath.IsEmpty() || !IFileManager::Get().FileExists(*Script))
		{
			UE_LOG(LogWBToolsMenu, Warning, TEXT("WB Tools entry '%s': Python script '%s' not found."), *Entry.Label.ToString(), *Script);
			return;
		}
		if (GEditor)
		{
			// The py console command comes from the Python Editor Script Plugin; without it the editor logs an unknown command.
			GEditor->Exec(nullptr, *FString::Printf(TEXT("py \"%s\""), *Script));
		}
	}

	void AddEntryFromData(UToolMenu* Menu, const FWB_ToolsMenuEntry& Entry, int32 Index)
	{
		FToolMenuSection& Section = Menu->FindOrAddSection(Entry.Section, FText::FromName(Entry.Section));
		Section.AddMenuEntry(
			FName(*FString::Printf(TEXT("WBToolsData_%d"), Index)),
			Entry.Label,
			Entry.ToolTip,
			FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([Entry]() { RunEntry(Entry); })));
	}

	void FillMenu(UToolMenu* Menu)
	{
		// Built-in tools: one section per registry section, in registry order.
		for (const FName& SectionName : FWB_ToolRegistry::GetSections())
		{
			FToolMenuSection& Section = Menu->AddSection(SectionName, FText::FromName(SectionName));
			for (const FWB_ToolDescriptor& Tool : FWB_ToolRegistry::GetTools())
			{
				if (Tool.Section == SectionName)
				{
					Section.AddMenuEntry(Tool.Id, Tool.Label, Tool.ToolTip, Tool.Icon,
						FUIAction(FExecuteAction::CreateStatic(&FWB_ToolRegistry::OpenTool, Tool.Id)));
				}
			}
		}

		// Extra entries, read at each opening of the menu: a new Editor Utility Widget needs no recompile.
		const UWB_ToolsMenuData* Data = GetDefault<UWB_ToolsDeveloperSettings>()->MenuData.LoadSynchronous();
		if (!Data)
		{
			UE_LOG(LogWBToolsMenu, Warning, TEXT("WB Tools: Menu Data is not set (Project Settings > Editor > WB Tools): only the built-in tools are shown."));
			return;
		}
		for (int32 Index = 0; Index < Data->Entries.Num(); ++Index)
		{
			AddEntryFromData(Menu, Data->Entries[Index], Index);
		}
	}

	void ExtendMainMenu()
	{
		FToolMenuOwnerScoped OwnerScoped(OwnerName);
		UToolMenu* MainMenu = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu"));
		FToolMenuSection& Section = MainMenu->FindOrAddSection(NAME_None);
		FToolMenuEntry& Entry = Section.AddSubMenu(TEXT("WBTools"),
			LOCTEXT("WBTools", "WB Tools"),
			LOCTEXT("WBToolsTip", "Wrecking Ball tools for the team: level sorting, gyms, debug keys..."),
			FNewToolMenuDelegate::CreateStatic(&FillMenu));
		Entry.InsertPosition = FToolMenuInsert(TEXT("Help"), EToolMenuInsertType::Before);
	}
}

void FWB_ToolsMenu::Register()
{
	using namespace WBToolsMenu;

	for (const FWB_ToolDescriptor& Tool : FWB_ToolRegistry::GetTools())
	{
		const TFunction<TSharedRef<SWidget>()> MakePanel = Tool.MakePanel;
		FGlobalTabmanager::Get()->RegisterNomadTabSpawner(Tool.Id, FOnSpawnTab::CreateLambda([MakePanel](const FSpawnTabArgs& Args)
			{
				return SNew(SDockTab).TabRole(ETabRole::NomadTab)[MakePanel()];
			}))
			.SetDisplayName(Tool.Label)
			.SetTooltipText(Tool.ToolTip)
			.SetMenuType(ETabSpawnerMenuType::Hidden);
	}

	StartupHandle = UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&ExtendMainMenu));
}

void FWB_ToolsMenu::Unregister()
{
	using namespace WBToolsMenu;

	UToolMenus::UnRegisterStartupCallback(StartupHandle);
	UToolMenus::UnregisterOwner(OwnerName);
	if (FSlateApplication::IsInitialized())
	{
		for (const FWB_ToolDescriptor& Tool : FWB_ToolRegistry::GetTools())
		{
			FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(Tool.Id);
		}
	}
}

#undef LOCTEXT_NAMESPACE

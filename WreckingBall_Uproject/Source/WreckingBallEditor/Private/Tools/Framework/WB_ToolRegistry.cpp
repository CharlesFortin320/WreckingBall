// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Framework/WB_ToolRegistry.h"

#include "Framework/Docking/TabManager.h"
#include "Tools/Retarget/SWB_RetargetPanel.h"
#include "Styling/AppStyle.h"
#include "Tools/AIInspector/SWB_AIInspectorPanel.h"
#include "Tools/Capture/SWB_UICapturesPanel.h"
#include "Tools/Collections/SWB_CollectionsPanel.h"
#include "Tools/CrateProfile/SWB_CrateProfilePanel.h"
#include "Tools/DebugKeys/SWB_DebugKeysPanel.h"
#include "Tools/FieldLayout/SWB_FieldLayoutPanel.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Gym/SWB_GymSelectorPanel.h"
#include "Tools/LevelCreator/SWB_LevelCreatorPanel.h"
#include "Tools/SortLevel/SWB_SortLevelPanel.h"
#include "Tools/UIKit/SWB_UIKitPanel.h"

#define LOCTEXT_NAMESPACE "WBToolRegistry"

namespace WBToolRegistry
{
	template <typename TPanel>
	FWB_ToolDescriptor Tool(FName Id, FName Section, const FText& Label, const FText& ToolTip, EWB_ToolContext Context, const FSlateIcon& Icon = FSlateIcon())
	{
		FWB_ToolDescriptor Descriptor;
		Descriptor.Id = Id;
		Descriptor.Section = Section;
		Descriptor.Label = Label;
		Descriptor.ToolTip = ToolTip;
		Descriptor.Icon = Icon;
		Descriptor.Context = Context;
		Descriptor.MakePanel = []() -> TSharedRef<SWidget> { return SNew(TPanel); };
		return Descriptor;
	}

	TArray<FWB_ToolDescriptor> BuildTools()
	{
		TArray<FWB_ToolDescriptor> Tools;

		// ---- One line per tool, in menu order ----
		Tools.Add(Tool<SWB_LevelCreatorPanel>(WBToolIds::CreateLevel, TEXT("Level"), LOCTEXT("CreateLevel", "Create Level"),
			LOCTEXT("CreateLevelTip", "Creates a level ready for a match from the template (Lv_Template): code of 3 digits (official) or 3 letters (gym), and a name."), EWB_ToolContext::None));
		Tools.Add(Tool<SWB_SortLevelPanel>(WBToolIds::SortLevel, TEXT("Level"), LOCTEXT("SortLevel", "Sort Level"),
			LOCTEXT("SortLevelTip", "Puts every actor of the open map in its Outliner folder and sub-level (rules in Project Settings > Editor > WB Tools)."), EWB_ToolContext::OpenMap,
			FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("ClassIcon.WorldSettings"))));
		Tools.Add(Tool<SWB_FieldLayoutPanel>(WBToolIds::FieldLayout, TEXT("Level"), LOCTEXT("FieldLayout", "Field Layout"),
			LOCTEXT("FieldLayoutTip", "Tactical layout of the open map (BP_FieldLayout): Upper / Center / Lower bands and the zone of each team. Create, generate a default layout, validate, debug in Play."), EWB_ToolContext::OpenMap));
		Tools.Add(Tool<SWB_CollectionsPanel>(WBToolIds::Collections, TEXT("Content"), LOCTEXT("Collections", "Collections"),
			LOCTEXT("CollectionsTip", "Builds your local Content Browser collections from the collection tags (Collection.*) of the Blueprints, Data Assets and maps."), EWB_ToolContext::None));
		Tools.Add(Tool<SWB_UIKitPanel>(WBToolIds::UIPalette, TEXT("Content"), LOCTEXT("UIPalette", "UI Palette"),
			LOCTEXT("UIPaletteTip", "Copies the UI palette (DA_UIPalette) into the CommonUI text styles, button styles and the material instances of the UI kit."), EWB_ToolContext::None));
		Tools.Add(Tool<SWB_UICapturesPanel>(WBToolIds::UICaptures, TEXT("Content"), LOCTEXT("UICaptures", "UI Captures"),
			LOCTEXT("UICapturesTip", "Captures the images of the menus: ball icons (ball studio) and official map shots (MapShot camera), saved as UI textures."), EWB_ToolContext::None));
		Tools.Add(Tool<SWB_CrateProfilePanel>(WBToolIds::CrateProfile, TEXT("Content"), LOCTEXT("CrateProfile", "Crate Profile"),
			LOCTEXT("CrateProfileTip", "Inner volume of a crate model (floor and rim corners), shared by its Blueprints: create or assign it, check it, see its corners. Generator: preview a fill from a recipe."), EWB_ToolContext::None));
		Tools.Add(Tool<SWB_RetargetPanel>(WBToolIds::Retarget, TEXT("Animation"), LOCTEXT("Retarget", "Retarget"),
			LOCTEXT("RetargetTip", "Copies animations from one character to another: IK Rigs, retargeter, chain mapping, batch retarget and the touch-ups of the target character."), EWB_ToolContext::None));
		Tools.Add(Tool<SWB_GymSelectorPanel>(WBToolIds::GymMode, TEXT("Gym"), LOCTEXT("GymMode", "Gym Mode"),
			LOCTEXT("GymModeTip", "Turns the open map into a gym and chooses the gym used by the next Play."), EWB_ToolContext::OpenMap));
		Tools.Add(Tool<SWB_DebugKeysPanel>(WBToolIds::DebugKeys, TEXT("Debug"), LOCTEXT("DebugKeys", "Debug Keys & Commands"),
			LOCTEXT("DebugKeysTip", "Debug keys (keyboard shortcuts of the Blueprints) and debug commands (WB.* console commands), read from the project."), EWB_ToolContext::None));
		Tools.Add(Tool<SWB_AIInspectorPanel>(WBToolIds::AIInspector, TEXT("Debug"), LOCTEXT("AIInspector", "AI Inspector"),
			LOCTEXT("AIInspectorTip", "Field bots of the Play In Editor: priority ladder, decision log, bot card (devis outils de debug de l'IA). Open it next to the viewport during PIE."), EWB_ToolContext::PIE));

		// Panels that do not derive from SWB_ToolPanelBase (the AI Inspector keeps its own layout over the kit).
		for (FWB_ToolDescriptor& Descriptor : Tools)
		{
			Descriptor.bCustomPanel = Descriptor.Id == WBToolIds::AIInspector;
		}
		return Tools;
	}
}

const TArray<FWB_ToolDescriptor>& FWB_ToolRegistry::GetTools()
{
	static const TArray<FWB_ToolDescriptor> Tools = WBToolRegistry::BuildTools();
	return Tools;
}

const FWB_ToolDescriptor* FWB_ToolRegistry::Find(FName Id)
{
	return GetTools().FindByPredicate([Id](const FWB_ToolDescriptor& Descriptor) { return Descriptor.Id == Id; });
}

TArray<FName> FWB_ToolRegistry::GetSections()
{
	TArray<FName> Sections;
	for (const FWB_ToolDescriptor& Descriptor : GetTools())
	{
		Sections.AddUnique(Descriptor.Section);
	}
	return Sections;
}

void FWB_ToolRegistry::OpenTool(FName Id)
{
	FGlobalTabmanager::Get()->TryInvokeTab(Id);
}

#undef LOCTEXT_NAMESPACE

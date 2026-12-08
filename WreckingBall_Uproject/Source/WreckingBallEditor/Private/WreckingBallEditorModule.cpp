// Fill out your copyright notice in the Description page of Project Settings.

#include "Modules/ModuleInterface.h"
#include "Modules/ModuleManager.h"
#include "ToolsetRegistry/UToolsetRegistry.h"

#include "Tools/Retarget/WB_RetargetToolset.h"
#include "Tools/Collections/WB_CollectionsLibrary.h"
#include "Tools/Collections/WB_CollectionsUI.h"
#include "Tools/FieldLayout/WB_FieldLayoutLibrary.h"
#include "Tools/Gym/WB_GymSelectorLibrary.h"
#include "Tools/Menu/WB_ToolsMenu.h"
#include "Tools/WB_ToolsStyle.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "Tools/Toolsets/WB_AIToolset.h"
#include "Tools/Toolsets/WB_ContentToolset.h"
#include "Tools/Toolsets/WB_LevelToolset.h"

/** Editor module of Wrecking Ball: registers the project's MCP toolsets and the WB Tools editor menu. */
class FWreckingBallEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UToolsetRegistry::RegisterToolsetClass(UWB_RetargetToolset::StaticClass());
		// WB Tools by domain (devis systematisation-wb-tools, 1.5): a new domain = a new toolset here.
		UToolsetRegistry::RegisterToolsetClass(UWB_LevelToolset::StaticClass());
		UToolsetRegistry::RegisterToolsetClass(UWB_ContentToolset::StaticClass());
		UToolsetRegistry::RegisterToolsetClass(UWB_AIToolset::StaticClass());
		FWB_ToolsMenu::Register();
		UWB_GymSelectorLibrary::ApplyPlayer1CameraPreference();
		UWB_CollectionsLibrary::RegisterAssetRegistryTags();
		FWB_CollectionsUI::Register();
		UWB_FieldLayoutLibrary::RegisterMapOpenValidation();
		UWB_AIInspectorLibrary::RegisterPIEHook();
	}

	virtual void ShutdownModule() override
	{
		UWB_AIInspectorLibrary::UnregisterPIEHook();
		UWB_FieldLayoutLibrary::UnregisterMapOpenValidation();
		FWB_CollectionsUI::Unregister();
		UWB_CollectionsLibrary::UnregisterAssetRegistryTags();
		FWB_ToolsMenu::Unregister();
		FWB_ToolsStyle::Shutdown();
		UToolsetRegistry::UnregisterToolsetClass(UWB_AIToolset::StaticClass());
		UToolsetRegistry::UnregisterToolsetClass(UWB_ContentToolset::StaticClass());
		UToolsetRegistry::UnregisterToolsetClass(UWB_LevelToolset::StaticClass());
		UToolsetRegistry::UnregisterToolsetClass(UWB_RetargetToolset::StaticClass());
	}
};

IMPLEMENT_MODULE(FWreckingBallEditorModule, WreckingBallEditor);

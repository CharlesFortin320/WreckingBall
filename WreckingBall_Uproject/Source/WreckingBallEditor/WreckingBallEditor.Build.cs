// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

// Editor-only module: tools for the editor and the unreal-mcp agent. Never packaged in the game.
public class WreckingBallEditor : ModuleRules
{
	public WreckingBallEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		// MCP toolsets: UToolsetDefinition and its registry.
		PrivateDependencyModuleNames.Add("ToolsetRegistry");

		// Retarget toolset: IK Rig, IK Retargeter and batch retarget. IKRig and IKRigEditor are public
		// because the toolset header uses their enums (ERetargetSourceOrTarget, ERetargetAutoAlignMethod).
		PublicDependencyModuleNames.AddRange(new string[] { "IKRig", "IKRigEditor" });
		PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AssetTools", "AssetRegistry", "EditorScriptingUtilities" });

		// IKRigEditor headers (retargeter controller) pull Slate widget classes. Also used by the WB Tools panels.
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// WB Tools (devis wb-tools): the game module (gym classes, team spawn point), the editor main menu,
		// the project settings, Editor Utility Widgets, Blueprint graph nodes, Enhanced Input and the clipboard.
		PublicDependencyModuleNames.AddRange(new string[] { "WreckingBall", "DeveloperSettings", "GameplayTags" });
		PrivateDependencyModuleNames.AddRange(new string[] { "ToolMenus", "Blutility", "UMG", "UMGEditor", "BlueprintGraph", "EnhancedInput", "InputCore", "ApplicationCore" });

		// WB Tools > Content > Collections: local collections, the Gameplay Tag picker, the Content Browser asset menu.
		PrivateDependencyModuleNames.AddRange(new string[] { "CollectionManager", "GameplayTagsEditor", "ContentBrowser" });

		// WB Tools > Animation > Retarget: asset pickers (SObjectPropertyEntryBox).
		PrivateDependencyModuleNames.AddRange(new string[] { "PropertyEditor", "ContentBrowserData" });

		// WB Tools > Level > Create Level: builds the navigation of the new level.
		PrivateDependencyModuleNames.Add("NavigationSystem");

		// WB Tools > Level > Sort Level: moves painted foliage instances to the foliage actor of another level.
		PrivateDependencyModuleNames.Add("Foliage");

		// WB Tools AI Builder (devis IA champ): builds the Blackboard and the Behavior Tree graphs from a JSON description.
		// AI Inspector (devis outils de debug de l'IA): reads the field AI structs of the game module (AIModule types in their headers).
		PublicDependencyModuleNames.Add("AIModule");
		PrivateDependencyModuleNames.AddRange(new string[] { "AIGraph", "BehaviorTreeEditor", "Json", "GraphEditor" });
		// WB Tools > Content > UI Palette (devis main-menu-hub): writes the CommonUI text and button styles of the UI kit.
		PrivateDependencyModuleNames.Add("CommonUI");
		// WB Tools > Content > UI Captures (devis main-menu-hub, lot I): flushes the render thread to read the captured images.
		PrivateDependencyModuleNames.Add("RenderCore");
		// WB Tools > Content > Crate Profile, generator (devis remplissage-caisses, lot 2): the preview actor of the crate Blueprint editor,
		// and the simple collision of the products (PhysicsCore: collision trace flag of a body setup).
		PrivateDependencyModuleNames.AddRange(new string[] { "Kismet", "PhysicsCore" });
	}
}

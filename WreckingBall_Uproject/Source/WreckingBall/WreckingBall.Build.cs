// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class WreckingBall : ModuleRules
{
	public WreckingBall(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });

		// Lot 9: per-piece Geometry Collection debris (component, removal facades, physics proxy).
		PrivateDependencyModuleNames.AddRange(new string[] { "GeometryCollectionEngine", "Chaos" });

		// Lot 10: physical materials and surface types for impact feedback.
		PrivateDependencyModuleNames.Add("PhysicsCore");

		// Lot 10: player feedback catalog (Gameplay Tags, project setting).
		PrivateDependencyModuleNames.AddRange(new string[] { "GameplayTags", "DeveloperSettings" });

		// Hub lot 6: seamless travel hub <-> match sets the transition map (UGameMapsSettings) from the session rules.
		PrivateDependencyModuleNames.Add("EngineSettings");

		// Footstep dust puff anim notify (UWB_AnimNotify_FootstepPuff spawns a Niagara system),
		// and UWB_NiagaraUILibrary (component of a Niagara UI Widget, NiagaraUIRenderer plugin).
		PrivateDependencyModuleNames.Add("Niagara");

		// Energy bar widget base class (UWB_EnergyBarWidget_Base derives from UUserWidget).
		// Slate also hosts the input pre-processor of UWB_LocalPlayersSubsystem (gamepads without a local player).
		PublicDependencyModuleNames.Add("UMG");
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Portrait cache keys use FUniqueNetIdWrapper::ToString for online players.
		PrivateDependencyModuleNames.Add("CoreOnline");

		// UI kit (devis main-menu-hub): UWB_UIPalette references the CommonUI text and button styles it fills (TS_*, BS_Toy_*).
		PrivateDependencyModuleNames.Add("CommonUI");

		// Soccer bots: AWB_SoccerAIController_Base derives from AAIController (public header), NavMesh paths,
		// and the input device mapper to tell which local players have a gamepad (also gamepad <-> local player in UWB_LocalPlayersSubsystem).
		PublicDependencyModuleNames.AddRange(new string[] { "AIModule", "GameplayTasks" });
		PrivateDependencyModuleNames.AddRange(new string[] { "NavigationSystem", "ApplicationCore" });

		// Shared match camera: AWB_SoccerCamera_Base derives from AGameplayCameraActorBase (public header).
		PublicDependencyModuleNames.Add("GameplayCameras");

		// Loading barrier (devis chargement A5b): FShaderPipelineCache::NumPrecompilesRemaining, logged with the image readiness of a new map.
		PrivateDependencyModuleNames.Add("RenderCore");

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}

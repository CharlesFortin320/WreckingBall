#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_SessionRulesData.generated.h"

class UWorld;
class UWB_LaunchRulesData;
class UWB_MatchFlowSettings;
class UWB_PassProfile;

/**
 * Rules of a play session (devis fondations-hub, section 3.1): player caps, arrival and departure timings in the hub, travel maps.
 * The single place for the session rules (DA_SessionRules_Default, set in Project Settings > Game > Wrecking Ball Session).
 * The match launch (vote, teams, maps, draw) has its own rules: UWB_LaunchRulesData.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design"))
class WRECKINGBALL_API UWB_SessionRulesData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Most humans in one session, all machines together (HM-01). A new human is refused beyond it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Players", meta = (ClampMin = "1"))
	int32 MaxHumansPerSession = 6;

	/** Most local players on one machine (HM-01): keyboard + gamepads. A new local player is refused beyond it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Players", meta = (ClampMin = "1", ClampMax = "4"))
	int32 MaxLocalPlayersPerMachine = 4;

	/** Most humans in one team (HM-01). Used by the provisional team split before a match (D4) and by the team screen (H8). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Players", meta = (ClampMin = "1"))
	int32 MaxPlayersPerTeam = 3;

	/** Look of a player who never had one (no save game yet, or an unreadable one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Look")
	FWB_PlayerLook DefaultPlayerLook;

	/** Looks drawn at random for the match bots (HM-09). Empty: the bots get a random look (H7). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Look")
	TArray<FWB_PlayerLook> BotLookPresets;

	/** Seconds of the Dash that brings an arriving player through the front door into the house (HM-07). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Hub", meta = (ClampMin = "0", Units = "s"))
	float EntryDashDuration = 0.6f;

	/** Seconds between the "Ding dong!" of an arriving player and the start of his entry Dash (HM-07). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Hub", meta = (ClampMin = "0", Units = "s"))
	float EntryAnnounceDelay = 0.8f;

	/**
	 * After the entry Dash, the arriving player walks on his own to the ArrivalPoint anchor of the AWB_HubEntryPoint, out of the door's swing,
	 * then gets the control. Most seconds of that walk: past it, the control is given back where the player stands (blocked path).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Hub", meta = (ClampMin = "0", Units = "s"))
	float EntryWalkMaxDuration = 2.f;

	/** Distance to the ArrivalPoint anchor (2D) at which the entry walk is over and the arriving player gets the control. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Hub", meta = (ClampMin = "1", Units = "cm"))
	float EntryWalkAcceptanceRadius = 30.f;

	/** Seconds of the fade of a leaving player's character before it is removed (HM-08). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Hub", meta = (ClampMin = "0", Units = "s"))
	float LeaveFadeDuration = 1.f;

	/**
	 * Pass settings of every character in the hub (HM-10, DA_Pass_Hub): replaces the PassProfile of the character's UWB_PlayerCommandComponent
	 * when it appears in the hub. Expected: bPassToAnyHuman on, aim assist on, no lift (flat free pass). Empty: the match pass stays, with a warning.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Hub")
	TObjectPtr<UWB_PassProfile> HubPassProfile;

	/** Empty map crossed by the seamless travel between the hub and a match (Lv_Transition). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Travel")
	TSoftObjectPtr<UWorld> TransitionMap;

	/** Map loaded at start and when a match ends (the hub). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Session|Travel")
	TSoftObjectPtr<UWorld> HubMap;

	/**
	 * Session rules of the project (Project Settings > Game > Wrecking Ball Session). None, with a warning in the log, when the setting is empty:
	 * the caller must then cancel its action.
	 */
	UFUNCTION(BlueprintPure, Category = "Session")
	static const UWB_SessionRulesData* GetSessionRules();
};

/** Project setting that points to the session rules used in game. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Wrecking Ball Session"))
class WRECKINGBALL_API UWB_SessionDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Session rules (DA_SessionRules_Default) read by UWB_SessionRulesData::GetSessionRules. Empty: arrivals, saves and travels are refused, with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Session")
	TSoftObjectPtr<UWB_SessionRulesData> SessionRules;

	/** Match launch rules (DA_LaunchRules) read by UWB_LaunchRulesData::GetLaunchRules. Empty: no match can be proposed in the hub, with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Session")
	TSoftObjectPtr<UWB_LaunchRulesData> LaunchRules;

	/** Rhythm of the match flow (DA_MatchFlow_Default) read by UWB_MatchFlowSettings::GetMatchFlowSettings. Empty: no fade, no hold, with a warning. */
	UPROPERTY(Config, EditAnywhere, Category = "Session")
	TSoftObjectPtr<UWB_MatchFlowSettings> MatchFlow;

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};

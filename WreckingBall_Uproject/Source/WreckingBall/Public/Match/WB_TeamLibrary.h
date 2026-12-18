#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Match/WB_TeamDefinitionData.h"
#include "WB_TeamLibrary.generated.h"

class AWB_PlayerState;

/**
 * Team helpers shared by every system (UI 3D devis, lot A): HUD, ground ring, overhead label, GameMode, bots.
 * The team lives in AWB_PlayerState. A pawn driven by a bot has no PlayerState: its team is then read from the copy kept by
 * its UWB_PlayerHitComponent (TeamIndex).
 */
UCLASS()
class WRECKINGBALL_API UWB_TeamLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Team of Actor: 0 = red, 1 = blue, -1 = no team or invalid Actor.
	 * Actor may be a pawn (its AWB_PlayerState, else the TeamIndex of its UWB_PlayerHitComponent), a controller or a PlayerState.
	 */
	UFUNCTION(BlueprintPure, Category = "Team")
	static int32 GetTeamOf(const AActor* Actor);

	/** True when A and B both have a team and it is the same team. False when one of them has no team or A is B. */
	UFUNCTION(BlueprintPure, Category = "Team")
	static bool AreTeammates(const AActor* A, const AActor* B);

	/** True when a PlayerController (a human player) controls Pawn. */
	UFUNCTION(BlueprintPure, Category = "Team")
	static bool IsHumanControlled(const APawn* Pawn);

	/**
	 * Teammate of From that best matches Direction (world, flattened): the smallest angle wins, the nearer one on a tie.
	 * Direction near zero (stick at rest): the nearest teammate. Never an opponent, never From itself.
	 * bOnlyAIControlled: only teammates driven by an AIController (a character switch never takes another human's character).
	 * bExcludeGoalkeeper: never the goalkeeper of the roster (UWB_TeamRosterComponent::IsGoalkeeper), for a character switch.
	 * GoalkeeperPenalty: subtracted from the alignment score (cosine of the angle, -1..1) of the goalkeeper, so a pass toward the front does not pick a
	 * goalkeeper standing behind; with the stick at rest the goalkeeper is picked only when no other teammate is left. 0: no penalty.
	 * bAnyTeamHumansOnly (off by default; the hub pass turns it on): no team filter, but only characters controlled by a human.
	 * None when no teammate matches.
	 */
	UFUNCTION(BlueprintPure, Category = "Team")
	static APawn* FindDirectionalAlly(const APawn* From, FVector Direction, bool bOnlyAIControlled, bool bExcludeGoalkeeper = false, float GoalkeeperPenalty = 0.f, bool bAnyTeamHumansOnly = false);

	/** AWB_PlayerState of Actor (a pawn, a controller or the PlayerState itself). None for a pawn driven by a bot. */
	UFUNCTION(BlueprintPure, Category = "Team")
	static AWB_PlayerState* GetWBPlayerState(const AActor* Actor);

	/** Team definitions set in Project Settings > Game > Wrecking Ball Teams. None, with a warning in the log, when the setting is empty. */
	UFUNCTION(BlueprintPure, Category = "Team")
	static const UWB_TeamDefinitionData* GetTeamDefinitions();

	/**
	 * Look of TeamIndex (name, label and ring colors, body material), the only place that decides it: the color chosen in the hub for this match
	 * (AWB_GameState_Base::GetTeamColors), else red and blue (Teams of the project team definitions: hub, gyms, map opened directly, editor).
	 * Returns false when the definitions are missing (warning in the log; OutDefinition is then a default white entry) or TeamIndex has no entry (OutDefinition is NoTeam).
	 */
	UFUNCTION(BlueprintPure, Category = "Team", meta = (WorldContext = "WorldContextObject", ReturnDisplayName = "Found"))
	static bool GetTeamDefinition(const UObject* WorldContextObject, int32 TeamIndex, FWB_TeamDefinition& OutDefinition);

	/**
	 * Server only. Team with the most goals: 0 or 1, -1 on a tie. Name and color of the winner: GetTeamDefinition.
	 * -1, with a warning in the log, when the GameMode does not give the score (WB Match Score Interface).
	 */
	UFUNCTION(BlueprintPure, Category = "Team", meta = (WorldContext = "WorldContextObject", ReturnDisplayName = "TeamIndex"))
	static int32 GetLeadingTeam(const UObject* WorldContextObject);

	/**
	 * True while the world is closing (end of Play, travel to another map) or when there is no world.
	 * Actors leave every overlap during that teardown: gate match events (ball out, goal...) with it
	 * so they do not start a pause or create a widget in a dying world.
	 */
	UFUNCTION(BlueprintPure, Category = "Match", meta = (WorldContext = "WorldContextObject", ReturnDisplayName = "TearingDown"))
	static bool IsWorldTearingDown(const UObject* WorldContextObject);
};

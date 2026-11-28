#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WB_TeamRosterProfile.generated.h"

class UWB_MatchFormatData;

/**
 * Settings of the match roster (devis match 3v3, lot A; devis match 4v4): match format, bots at start, switch delay and the
 * fallback placement used when a team has no AWB_TeamSpawnPoint or no goalkeeper spawn. Asset: DA_TeamRoster_Default, set on the
 * UWB_TeamRosterComponent of BP_SoccerGamemode.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Match"))
class WRECKINGBALL_API UWB_TeamRosterProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * Format of the match (DA_MatchFormat_4v4 by default, DA_MatchFormat_3v3 for A/B tests): the field places of each team, their roles and the
	 * dedicated goalkeeper. Humans take the field places of their team (Center first), bots fill the rest. Required: empty, BuildRoster is refused
	 * (warning). A gym, or UWB_TeamRosterComponent::SetMatchFormatOverride, may use another format.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
	TObjectPtr<UWB_MatchFormatData> DefaultMatchFormat;

	/** True: the bots play as soon as the match starts. False (debug): the bot characters stand still until ToggleBots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
	bool bStartBotsOnPlay = false;

	/** Minimum time in seconds between two character switches (or passes) of the same player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Switch", meta = (ClampMin = "0", Units = "Seconds"))
	float SwitchCooldown = 0.2f;

	/**
	 * True: the switch / pass button also sprints. Held at least SprintHoldTime: the sprint starts (and stops on release); with the ball, the pass
	 * still charges and leaves on release. Without the ball, the switch happens on a short tap (released before SprintHoldTime), not on the press.
	 * False: the button switches on the press and never sprints.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Switch|Sprint")
	bool bSprintOnHold = false;

	/** Seconds the switch / pass button must be held before the sprint starts. A shorter tap without the ball switches character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Switch|Sprint", meta = (ClampMin = "0.05", Units = "Seconds", EditCondition = "bSprintOnHold"))
	float SprintHoldTime = 0.2f;

	/**
	 * True: when a bot teammate of a human takes the ball (loose ball after a lost dribble, rebound, interception...), that human takes the bot at once.
	 * With several humans in the team, the one who held the ball last in that team, else the nearest. False: the human keeps its character.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Switch")
	bool bTakeBotCarrier = false;

	/** Fallback placement (no AWB_TeamSpawnPoint for a team, or a missing place): distance in cm from the world origin to the characters. Keep it larger than the ball so nobody appears on it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback", meta = (ClampMin = "50", Units = "Centimeters"))
	float FallbackRadius = 350.f;

	/** Fallback placement: distance in cm between two characters of the same team, along the circle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback", meta = (ClampMin = "50", Units = "Centimeters"))
	float FallbackSpacing = 180.f;

	/**
	 * Fallback placement of a goalkeeper when its goal has no UWB_GoalkeeperSpawnComponent: distance in cm in front of the goal line, toward the field.
	 * Without a goal either, the goalkeeper stands in the fallback circle with its team.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fallback", meta = (ClampMin = "0", Units = "Centimeters"))
	float GoalkeeperFallbackDistance = 150.f;
};

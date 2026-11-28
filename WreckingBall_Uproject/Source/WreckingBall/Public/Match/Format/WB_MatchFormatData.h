#pragma once

#include "CoreMinimal.h"
#include "AI/Team/WB_SoccerTeamTypes.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WB_MatchFormatData.generated.h"

/** One field place of a match format: where the character stands (Match.Place.*) and the role it plays. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_MatchFieldSlot
{
	GENERATED_BODY()

	/** Field place: Match.Place.Center, Left or Right (a place of BP_TeamSpawnPoint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MatchFormat", meta = (Categories = "Match.Place"))
	FGameplayTag Place;

	/** Role of the character of this place, kept for the whole match: Attacker or Defender. None: the team coordinator gives the role (3v3 rule). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MatchFormat")
	EWB_SoccerRole StartRole = EWB_SoccerRole::None;
};

/**
 * Format of a match (devis match 4v4, lot 1): the field places of each team and their roles, and the dedicated goalkeeper.
 * Assets DA_MatchFormat_4v4 (default: Center = Attacker, Left / Right = Defenders) and DA_MatchFormat_3v3 (2 field places, coordinator roles).
 * The roster reads UWB_TeamRosterProfile::DefaultMatchFormat; a gym may use another one (UWB_GymDefinition::MatchFormat).
 * Characters per team = the field places, + 1 when bHasDedicatedGoalkeeper.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Match"))
class WRECKINGBALL_API UWB_MatchFormatData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Name of the format shown in the logs and the debug menu (for example "4 versus 4"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MatchFormat")
	FText FormatName;

	/** Field places of each team, in fill order: the humans of a team take them in ID order (the first one, Center, first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MatchFormat", meta = (TitleProperty = "{Place} - {StartRole}"))
	TArray<FWB_MatchFieldSlot> FieldSlots;

	/**
	 * True: each team also has a goalkeeper bot on the Goalkeeper place (in front of its goal), from the kickoff to the end. It is never driven by a human
	 * and the coordinator never gives the Goalkeeper role to anyone else. False: no goalkeeper place; the coordinator picks a goalkeeper (legacy rule).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MatchFormat")
	bool bHasDedicatedGoalkeeper = true;

	/** Number of field places of each team (FieldSlots). */
	UFUNCTION(BlueprintPure, Category = "MatchFormat")
	int32 GetFieldPlayerCount() const { return FieldSlots.Num(); }

	/** Number of characters of each team: the field places, plus the goalkeeper when bHasDedicatedGoalkeeper. */
	UFUNCTION(BlueprintPure, Category = "MatchFormat")
	int32 GetCharactersPerTeam() const { return FieldSlots.Num() + (bHasDedicatedGoalkeeper ? 1 : 0); }

	/** Role of Place (Match.Place.*): Goalkeeper for the Goalkeeper place, the StartRole of its field slot, else None (coordinator, or a place not in this format). */
	UFUNCTION(BlueprintPure, Category = "MatchFormat")
	EWB_SoccerRole GetStartRoleOfPlace(FGameplayTag Place) const;

	/** Every place of a team in order: the field places, then the Goalkeeper place when bHasDedicatedGoalkeeper. */
	UFUNCTION(BlueprintPure, Category = "MatchFormat")
	TArray<FGameplayTag> GetTeamPlaces() const;
};

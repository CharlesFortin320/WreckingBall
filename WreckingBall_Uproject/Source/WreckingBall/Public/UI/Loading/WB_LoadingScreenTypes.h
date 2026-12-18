#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Match/WB_TeamDefinitionData.h"
#include "WB_LoadingScreenTypes.generated.h"

class UTexture2D;

/** One card of the loading screen: a human (local or online) or a bot. A local copy: it stays valid while the PlayerStates travel. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_LoadingPlayerEntry
{
	GENERATED_BODY()

	/** Unique id of the player in the session (APlayerState::GetPlayerId), never a slot index (R3). -1 for a bot card. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	int32 PlayerId = -1;

	/** Name of the player, not truncated (the card truncates it, HM-03). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	FText DisplayName;

	/** Team of the player (0 or 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	int32 TeamIndex = -1;

	/** Color of the avatar disc (the team color). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	FLinearColor Color = FLinearColor::White;

	/** Text in the avatar disc: P1-P4 (local player of this machine), the initial of the name (online player), COM (bot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	FText Label;

	/** True for a bot card: always Ready, name in italics. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	bool bIsBot = false;

	/** True when the player plays on this machine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	bool bIsLocalToThisMachine = false;

	/** Load state (Loading.State.*): Ready, Loading, Connecting, Dropped. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading", meta = (Categories = "Loading.State"))
	FGameplayTag LoadState;

	/** Map load percentage (0 to 100) shown in the Loading state. -1: unknown, the card shows the bar without a number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	int32 LoadPercent = -1;
};

/** One team of the loading screen: its look (name, colors) and its order on screen. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_LoadingTeamEntry
{
	GENERATED_BODY()

	/** Team index (0 or 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	int32 TeamIndex = -1;

	/** Look of the team in this match (UWB_TeamLibrary::GetTeamDefinition, launch colors included): name, colors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	FWB_TeamDefinition Definition;
};

/** What the loading screen shows (devis loading-screen, section 3.1): the next map, the two teams and their cards. Taken before leaving, updated by the network. */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_LoadingRoster
{
	GENERATED_BODY()

	/** Name of the next map (UWB_MapInfo::DisplayName). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	FText MapDisplayName;

	/** Package of the next map (/Game/...), read for the load percentage. None when unknown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	FName MapPackageName;

	/** Plan of the next map (UWB_MapInfo::LoadingPlanTexture). Empty: the generic field is shown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TSoftObjectPtr<UTexture2D> PlanTexture;

	/** The two teams, in team index order (0, then 1). Empty for a screen without teams (return to the hub). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TArray<FWB_LoadingTeamEntry> Teams;

	/** Every card: humans and bots of both teams. Read a team in screen order with UWB_LoadingScreenSubsystem::GetTeamCards. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading")
	TArray<FWB_LoadingPlayerEntry> Players;
};

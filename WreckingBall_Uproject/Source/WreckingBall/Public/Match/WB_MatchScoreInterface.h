#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "WB_MatchScoreInterface.generated.h"

/**
 * Score of the match, read by C++ (devis nettoyage-doublons, lot D4: replaces the reads of the score variables by name).
 * Implemented in Blueprint by the game mode (BP_SoccerGamemode: ScoreRed, ScoreBlue).
 */
UINTERFACE(BlueprintType, MinimalAPI, meta = (DisplayName = "WB Match Score Interface"))
class UWB_MatchScoreInterface : public UInterface
{
	GENERATED_BODY()
};

class WRECKINGBALL_API IWB_MatchScoreInterface
{
	GENERATED_BODY()

public:
	/** Goals scored by a team: 0 = red, 1 = blue. Call it with Execute_GetTeamScore from C++. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Match|Score", meta = (ReturnDisplayName = "Score"))
	int32 GetTeamScore(int32 TeamIndex) const;
};

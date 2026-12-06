#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/**
 * Tags AI.Measure.*, AI.Draw.*, AI.Coord.* and AI.Keeper.* used by the C++ of the AI (devis IA champ, rule 8). Declared in Config/Tags/AIDebugTags.ini
 * (with the AI.Branch.* tags of the trees), read once and cached here.
 */
namespace WBAITags
{
	WRECKINGBALL_API const FGameplayTag& MeasureEnemyGoalCoverage();
	WRECKINGBALL_API const FGameplayTag& MeasureOwnGoalCoverage();
	WRECKINGBALL_API const FGameplayTag& MeasureBlockedShotLines();
	WRECKINGBALL_API const FGameplayTag& MeasureWallAheadRatio();
	WRECKINGBALL_API const FGameplayTag& MeasureCarrierPressure();
	WRECKINGBALL_API const FGameplayTag& MeasurePassTarget();
	WRECKINGBALL_API const FGameplayTag& MeasureNearestEnemyDist();
	WRECKINGBALL_API const FGameplayTag& MeasureTargetDist();
	WRECKINGBALL_API const FGameplayTag& MeasureGoalDist();
	WRECKINGBALL_API const FGameplayTag& MeasureCarrierToOwnGoalDist();
	WRECKINGBALL_API const FGameplayTag& MeasurePathVsWall();
	WRECKINGBALL_API const FGameplayTag& MeasureEnemyGoalSeen();
	WRECKINGBALL_API const FGameplayTag& MeasurePassLineObject();
	WRECKINGBALL_API const FGameplayTag& MeasureShieldThief();

	WRECKINGBALL_API const FGameplayTag& DrawDashCharge();
	WRECKINGBALL_API const FGameplayTag& DrawThrowCharge();
	WRECKINGBALL_API const FGameplayTag& DrawSentinelWillBuild();
	WRECKINGBALL_API const FGameplayTag& DrawSentinelThrowTarget();
	WRECKINGBALL_API const FGameplayTag& DrawKickWallChoice();
	WRECKINGBALL_API const FGameplayTag& DrawShotChoice();
	WRECKINGBALL_API const FGameplayTag& DrawKickoffChoice();
	WRECKINGBALL_API const FGameplayTag& DrawFeintRead();

	WRECKINGBALL_API const FGameplayTag& CoordBand();
	WRECKINGBALL_API const FGameplayTag& CoordTask();
	WRECKINGBALL_API const FGameplayTag& CoordTarget();
	WRECKINGBALL_API const FGameplayTag& CoordTokens();
	WRECKINGBALL_API const FGameplayTag& CoordWallMemory();

	/** Root branches of the goalkeeper brain (AI.Keeper.*), in the priority order of ChooseGoalkeeperIntent. */
	WRECKINGBALL_API const FGameplayTag& KeeperBallInHands();
	WRECKINGBALL_API const FGameplayTag& KeeperThreatReceive();
	WRECKINGBALL_API const FGameplayTag& KeeperThreatReturn();
	WRECKINGBALL_API const FGameplayTag& KeeperThreatClaim();
	WRECKINGBALL_API const FGameplayTag& KeeperThreatGuard();
	WRECKINGBALL_API const FGameplayTag& KeeperCalmReceive();
	WRECKINGBALL_API const FGameplayTag& KeeperCalmShield();
	/** Branch Index (0 to KeeperBranchCount - 1) of the goalkeeper brain, in priority order. */
	WRECKINGBALL_API const FGameplayTag& KeeperBranch(int32 Index);
	constexpr int32 KeeperBranchCount = 7;

	WRECKINGBALL_API const FGameplayTag& KeeperMeasureThreat();
	WRECKINGBALL_API const FGameplayTag& KeeperMeasureAtPost();
	WRECKINGBALL_API const FGameplayTag& KeeperMeasureShieldCoverage();
}

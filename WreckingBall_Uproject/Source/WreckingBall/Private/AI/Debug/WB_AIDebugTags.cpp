#include "AI/Debug/WB_AIDebugTags.h"

// Each tag is requested once (Config/Tags/AIDebugTags.ini). A missing tag stays empty and logs a warning (ErrorIfNotFound off: no crash in a test map).
#define WB_AI_TAG(Function, Name) \
	const FGameplayTag& Function() \
	{ \
		static const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(TEXT(Name)), false); \
		return Tag; \
	}

namespace WBAITags
{
	WB_AI_TAG(MeasureEnemyGoalCoverage, "AI.Measure.EnemyGoalCoverage")
	WB_AI_TAG(MeasureOwnGoalCoverage, "AI.Measure.OwnGoalCoverage")
	WB_AI_TAG(MeasureBlockedShotLines, "AI.Measure.BlockedShotLines")
	WB_AI_TAG(MeasureWallAheadRatio, "AI.Measure.WallAheadRatio")
	WB_AI_TAG(MeasureCarrierPressure, "AI.Measure.CarrierPressure")
	WB_AI_TAG(MeasurePassTarget, "AI.Measure.PassTarget")
	WB_AI_TAG(MeasureNearestEnemyDist, "AI.Measure.NearestEnemyDist")
	WB_AI_TAG(MeasureTargetDist, "AI.Measure.TargetDist")
	WB_AI_TAG(MeasureGoalDist, "AI.Measure.GoalDist")
	WB_AI_TAG(MeasureCarrierToOwnGoalDist, "AI.Measure.CarrierToOwnGoalDist")
	WB_AI_TAG(MeasurePathVsWall, "AI.Measure.PathVsWall")
	WB_AI_TAG(MeasureEnemyGoalSeen, "AI.Measure.EnemyGoalSeen")
	WB_AI_TAG(MeasurePassLineObject, "AI.Measure.PassLineObject")
	WB_AI_TAG(MeasureShieldThief, "AI.Measure.ShieldThief")

	WB_AI_TAG(DrawDashCharge, "AI.Draw.DashCharge")
	WB_AI_TAG(DrawThrowCharge, "AI.Draw.ThrowCharge")
	WB_AI_TAG(DrawSentinelWillBuild, "AI.Draw.SentinelWillBuild")
	WB_AI_TAG(DrawSentinelThrowTarget, "AI.Draw.SentinelThrowTarget")
	WB_AI_TAG(DrawKickWallChoice, "AI.Draw.KickWallChoice")
	WB_AI_TAG(DrawShotChoice, "AI.Draw.ShotChoice")
	WB_AI_TAG(DrawKickoffChoice, "AI.Draw.KickoffChoice")
	WB_AI_TAG(DrawFeintRead, "AI.Draw.FeintRead")

	WB_AI_TAG(CoordBand, "AI.Coord.Band")
	WB_AI_TAG(CoordTask, "AI.Coord.Task")
	WB_AI_TAG(CoordTarget, "AI.Coord.Target")
	WB_AI_TAG(CoordTokens, "AI.Coord.Tokens")
	WB_AI_TAG(CoordWallMemory, "AI.Coord.WallMemory")

	WB_AI_TAG(KeeperBallInHands, "AI.Keeper.BallInHands")
	WB_AI_TAG(KeeperThreatReceive, "AI.Keeper.ThreatReceive")
	WB_AI_TAG(KeeperThreatReturn, "AI.Keeper.ThreatReturn")
	WB_AI_TAG(KeeperThreatClaim, "AI.Keeper.ThreatClaim")
	WB_AI_TAG(KeeperThreatGuard, "AI.Keeper.ThreatGuard")
	WB_AI_TAG(KeeperCalmReceive, "AI.Keeper.CalmReceive")
	WB_AI_TAG(KeeperCalmShield, "AI.Keeper.CalmShield")

	const FGameplayTag& KeeperBranch(int32 Index)
	{
		static const FGameplayTag None;
		switch (Index)
		{
		case 0:  return KeeperBallInHands();
		case 1:  return KeeperThreatReceive();
		case 2:  return KeeperThreatReturn();
		case 3:  return KeeperThreatClaim();
		case 4:  return KeeperThreatGuard();
		case 5:  return KeeperCalmReceive();
		case 6:  return KeeperCalmShield();
		default: return None;
		}
	}

	WB_AI_TAG(KeeperMeasureThreat, "AI.Keeper.Measure.Threat")
	WB_AI_TAG(KeeperMeasureAtPost, "AI.Keeper.Measure.AtPost")
	WB_AI_TAG(KeeperMeasureShieldCoverage, "AI.Keeper.Measure.ShieldCoverage")
}

#undef WB_AI_TAG

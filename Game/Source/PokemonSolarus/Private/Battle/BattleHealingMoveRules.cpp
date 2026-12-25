#include "BattleHealingMoveRules.h"

#include "Battle/BattleFieldSideConditions.h"

namespace BattleHealingMoveRulesPrivate
{
	constexpr int64 Q12Neutral = 4096;
	constexpr int64 Q12Half = 2048;
	constexpr int64 Q12Quarter = 1024;
	/** Showdown authors the sun heal as 0.667, which truncates to this value. */
	constexpr int64 Q12TwoThirds = 2732;
}

int32 FBattleHealingMoveRules::GetWeatherHealAmount(
	const int32 MaximumHP,
	const FConditionId& EffectiveWeatherId)
{
	using namespace BattleHealingMoveRulesPrivate;
	const int64 FactorQ12 = !EffectiveWeatherId.IsValid()
		? Q12Half
		: EffectiveWeatherId == FBattleFieldSideConditionRules::GetSunId()
			? Q12TwoThirds
			: Q12Quarter;
	const int64 Scaled = static_cast<int64>(MaximumHP) * FactorQ12;
	return static_cast<int32>((Scaled + Q12Half - 1) / Q12Neutral);
}

int32 FBattleHealingMoveRules::GetSunBoostedStageChange(
	const int32 AuthoredStages,
	const bool bSunEffective)
{
	return bSunEffective ? AuthoredStages * 2 : AuthoredStages;
}

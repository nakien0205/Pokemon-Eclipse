#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

/** Pure amounts for moves whose healing or stat change depends on the weather. */
class FBattleHealingMoveRules
{
public:
	/**
	 * Moonlight and Synthesis: half of the maximum HP, two thirds in sun, and one quarter in any
	 * other weather. An exact half rounds down. An invalid weather ID means no weather applies.
	 */
	[[nodiscard]] static int32 GetWeatherHealAmount(
		int32 MaximumHP,
		const FConditionId& EffectiveWeatherId);

	/** Growth: doubles the authored stage change while sun is effective for the user. */
	[[nodiscard]] static int32 GetSunBoostedStageChange(int32 AuthoredStages, bool bSunEffective);
};

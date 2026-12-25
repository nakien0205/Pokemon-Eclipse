#pragma once

#include "Battle/BattleAbility.h"
#include "Battle/BattleState.h"

/** Answers whether an active battler's ability currently removes every weather effect. */
namespace BattleWeatherSuppression
{
	/** The weather itself stays on the field and keeps counting down while this is true. */
	inline bool IsActive(
		const TArray<FBattleActivePositionState>& ActivePositions,
		const TArray<FBattleBattlerState>& Battlers)
	{
		return ActivePositions.ContainsByPredicate(
			[&Battlers](const FBattleActivePositionState& Position)
			{
				return Position.bAvailable && Position.BattlerId.IsValid()
					&& Battlers.ContainsByPredicate(
						[&Position](const FBattleBattlerState& Battler)
						{
							return Battler.BattlerId == Position.BattlerId
								&& Battler.CurrentHP > 0 && !Battler.bFainted
								&& !Battler.bCaptured && !Battler.bRemoved
								&& FBattleAbilityRules::ShouldSuppressWeather(
									Battler.AbilityId, Battler.bAbilitySuppressed);
						});
			});
	}
}

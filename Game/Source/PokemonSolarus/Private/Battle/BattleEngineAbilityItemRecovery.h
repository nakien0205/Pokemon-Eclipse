#pragma once

#include "Battle/BattleState.h"

/**
 * End-of-turn item gains (Gen VII): Harvest regrows the holder's own consumed Berry, and
 * Pickup takes an item another active battler consumed this turn.
 */
namespace BattleEngineAbilityItemRecovery
{
	/** The gained item takes effect at once when its condition already holds. */
	void Resolve(
		FBattleEngineState& State,
		const FBattleTriggerEffectRequest& Request,
		FBattleBattlerState& Holder,
		const FBattleActivePositionState& Active,
		FResolutionId ResolutionId,
		TArray<FBattleEvent>& Events);
}

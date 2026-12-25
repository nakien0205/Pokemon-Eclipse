#pragma once

#include "Battle/BattleState.h"

/** End-of-turn healing from a volatile condition on its own holder: Aqua Ring and Ingrain. */
namespace BattleEngineResidualHealing
{
	/** Heals 1/16 of maximum HP, at least 1; does nothing at full HP. */
	void Resolve(
		FBattleEngineState& State,
		const FConditionId& ConditionId,
		FBattleBattlerState& Holder,
		const FBattleActivePositionState& Active,
		FResolutionId ResolutionId,
		TArray<FBattleEvent>& Events);
}

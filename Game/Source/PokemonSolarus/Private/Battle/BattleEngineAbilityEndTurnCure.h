#pragma once

#include "Battle/BattleState.h"

/** End-of-turn major status cures by the holder's own ability: Shed Skin and Hydration. */
namespace BattleEngineAbilityEndTurnCure
{
	/** Shed Skin draws once per turn while the holder has a status; Hydration needs effective rain. */
	void Resolve(
		FBattleEngineState& State,
		const FBattleTriggerEffectRequest& Request,
		FBattleBattlerState& Holder,
		const FBattleActivePositionState& Active,
		FResolutionId ResolutionId,
		TArray<FBattleEvent>& Events);
}

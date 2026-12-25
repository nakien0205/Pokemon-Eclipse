#pragma once

#include "Battle/BattleState.h"

/** Healer (Gen VII): at the end of the turn the holder may cure its active ally's major status. */
namespace BattleEngineAbilityHealer
{
	/** Draws once per ally that has a major status; does nothing in a Single battle. */
	void Resolve(
		FBattleEngineState& State,
		const FBattleTriggerEffectRequest& Request,
		const FBattleBattlerState& Holder,
		const FBattleActivePositionState& Active,
		FResolutionId ResolutionId,
		TArray<FBattleEvent>& Events);
}

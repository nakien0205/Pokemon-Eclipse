#pragma once

#include "Battle/BattleState.h"

/** Counts the extra PP a move costs because of the opposing side's Pressure (Gen VII). */
namespace BattleEngineAbilityPressure
{
	/**
	 * One PP per living opposing holder the move targets. Moves on the whole field count every
	 * opposing holder, and so do Spikes, Toxic Spikes, and Stealth Rock; Sticky Web and other
	 * side moves count none.
	 */
	int32 CountExtraPP(
		const FBattleEngineState& State,
		const FBattleMoveDefinition& Move,
		EBattleSide UserSide,
		const FBattleTargetResolutionResult& TargetResolution);
}

#pragma once

#include "Battle/BattleDefinitions.h"

struct FBattleEffectiveTypes;
struct FBattleObservedBattler;

/** Moves the opponent AI must treat as doing nothing in the state it can see. */
namespace BattleOpponentMoveUsability
{
	/**
	 * Whether the move cannot affect this target for a reason other than the type chart: Dream Eater
	 * on a target that is awake, Sheer Cold on an Ice type, or Burn Up by a user without its type.
	 */
	[[nodiscard]] bool IsUselessAgainst(
		const FBattleMoveDefinition& Move,
		const FBattleEffectiveTypes& UserTypes,
		const FBattleObservedBattler& Target,
		const FBattleEffectiveTypes& TargetTypes);
}

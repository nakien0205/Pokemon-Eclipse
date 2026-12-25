#pragma once

#include "Battle/BattleDefinitions.h"

/** Effects that run on the turn a two-turn move charges (Skull Bash raises Defense). */
namespace BattleChargeTurnEffects
{
	/** Whether the effect runs on the charging turn instead of the release. */
	[[nodiscard]] bool IsChargeTurnEffect(const FBattleMoveEffectDescriptor& Effect);

	/**
	 * Whether every such effect is a certain stat change of the user, authored between the move's
	 * Charge and its Damage. A move without them is valid here.
	 */
	[[nodiscard]] bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
}

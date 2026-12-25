#pragma once

#include "Battle/BattleDefinitions.h"

/** Authoring rule for effects that reuse the previous effect's secondary roll. */
namespace BattleMoveSharedChance
{
	/**
	 * Whether every SharesPreviousChance effect directly follows a self stat change with the
	 * same percentage chance, so one draw decides the whole group. A move without the flag is valid.
	 */
	[[nodiscard]] bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
}

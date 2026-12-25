#pragma once

#include "Battle/BattleDefinitions.h"

/** Authoring rule for moves that knock their own user out. */
namespace BattleUserFaintRules
{
	/**
	 * Whether the move's UserFaintsOnHit flag is usable: a move with it selects one opponent and has
	 * neither the unconditional faint nor a rampage. A move without it is valid here.
	 */
	[[nodiscard]] bool AreFlagsValid(const FBattleMoveDefinition& Move);
}

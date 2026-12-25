#pragma once

#include "Battle/BattleDefinitions.h"

/**
 * Authoring rule for RandomMajorStatus, SplashTargetAllies, UserLosesMoveType, and GroundTarget,
 * which follow a move's damage.
 */
namespace BattleAddedEffectValidation
{
	/** Whether every such effect has a usable shape. A move without them is valid. */
	[[nodiscard]] bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
}

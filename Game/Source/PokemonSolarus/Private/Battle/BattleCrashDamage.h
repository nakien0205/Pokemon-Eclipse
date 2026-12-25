#pragma once

#include "Battle/BattleDefinitions.h"

/** Crash damage (Jump Kick, High Jump Kick): a Recoil effect that applies only when the move hits nobody. */
namespace BattleCrashDamage
{
	/** Whether the effect is crash damage and not ordinary recoil. */
	[[nodiscard]] bool IsCrashEffect(const FBattleMoveEffectDescriptor& Effect);

	/** The move's crash effect, or null. */
	[[nodiscard]] const FBattleMoveEffectDescriptor* FindCrashEffect(const FBattleMoveDefinition& Move);

	/** HP the crash costs: the authored fraction of the maximum HP, rounded down, at least 1. */
	[[nodiscard]] int32 GetDamage(const FBattleMoveEffectDescriptor& Effect, int32 MaximumHP);

	/**
	 * Whether the OnMoveFailure flag sits only on one certain Recoil effect on the user that costs a
	 * fraction of the maximum HP, after the Damage effect. A move without the flag is valid.
	 */
	[[nodiscard]] bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
}

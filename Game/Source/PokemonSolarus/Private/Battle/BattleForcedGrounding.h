#pragma once

#include "Battle/BattleDefinitions.h"

struct FBattleBattlerState;
struct FBattleFieldState;

/** What keeps a battler on the ground whatever its type, Ability, or item says. */
namespace BattleForcedGrounding
{
	/** Smack Down's marker condition, which lasts until its holder leaves the field. */
	[[nodiscard]] FConditionId GetSmackDownId();

	/** Whether Smack Down brought the battler down. */
	[[nodiscard]] bool IsSmackedDown(const FBattleBattlerState& Battler);

	/** Whether Gravity is currently active on the field. */
	[[nodiscard]] bool IsGravityActive(const FBattleFieldState& Field);

	/** Whether Smack Down, Ingrain, or Gravity holds the battler on the ground. */
	[[nodiscard]] bool IsForcedToGround(
		const FBattleBattlerState& Battler,
		const FBattleFieldState& Field);
}

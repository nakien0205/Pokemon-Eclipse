#pragma once

struct FBattleBattlerState;

/** Ingrain: what being rooted changes for its holder. */
namespace BattleIngrain
{
	/** Whether the battler is rooted: on the ground whatever its type, Ability, or item says. */
	[[nodiscard]] bool IsRooted(const FBattleBattlerState& Battler);
}

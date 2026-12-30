#pragma once

#include "Battle/BattleTypeChart.h"

/** The one answer to how effective a move is against a set of types, special rules included. */
namespace BattleMoveEffectiveness
{
	/** What the target and the user bring to the matchup. */
	struct FFacts
	{
		EPokemonType PrimaryType = EPokemonType::Invalid;
		EPokemonType SecondaryType = EPokemonType::Invalid;
		/** The user's Scrappy or target's Foresight: a Ghost part does not count. */
		bool bIgnoresGhostPart = false;
		/** The target has Miracle Eye: a Dark part does not count for a Psychic move. */
		bool bIgnoresDarkPart = false;
		/** The target is held on the ground: a Flying part does not count for a Ground move. */
		bool bForcedToGround = false;
		/**
		 * The target floats with Magnet Rise or Telekinesis: a Ground move does not affect it unless
		 * it is held on the ground. Set by projections; the executor has its own immunity step.
		 */
		bool bVolatileMakesAirborne = false;
	};

	/**
	 * Resolves the exact multiplier. Freeze-Dry counts a Water part as weak. A target left with no
	 * type is neutral. Fails for a duplicate type, an unknown type, or a move without a type.
	 */
	[[nodiscard]] bool TryResolve(
		const FBattleTypeChart& TypeChart,
		const FBattleMoveDefinition& Move,
		const FFacts& Facts,
		FBattleTypeEffectiveness& OutEffectiveness);
}

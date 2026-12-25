#pragma once

#include "Battle/BattleTypeChart.h"

struct FBattleBattlerState;
struct FBattleObservedBattler;

/**
 * The types a battler has right now, which can differ from its species' types. Both are Invalid
 * for a battler that burned away its only type.
 */
struct FBattleEffectiveTypes
{
	EPokemonType PrimaryType = EPokemonType::Invalid;
	EPokemonType SecondaryType = EPokemonType::Invalid;

	[[nodiscard]] bool Has(const EPokemonType Type) const
	{
		return PrimaryType == Type || SecondaryType == Type;
	}

	/** The chart's multiplier for an attacking type; a battler without a type takes neutral damage. */
	[[nodiscard]] bool TryGetEffectiveness(
		const FBattleTypeChart& TypeChart,
		EPokemonType AttackingType,
		FBattleTypeEffectiveness& OutEffectiveness) const;

	/**
	 * The species types without Fire after Burn Up and without Flying while Roost is active. A pure
	 * Flying type becomes Normal, unless Burn Up already took its other type.
	 */
	[[nodiscard]] static FBattleEffectiveTypes Resolve(
		const FBattleSpeciesFormDefinition& Species,
		const FBattleBattlerState& Battler);

	/** The current types an observer was told, or the species types when it was told none. */
	[[nodiscard]] static FBattleEffectiveTypes ResolveObserved(
		const FBattleSpeciesFormDefinition& Species,
		const FBattleObservedBattler& Battler);
};

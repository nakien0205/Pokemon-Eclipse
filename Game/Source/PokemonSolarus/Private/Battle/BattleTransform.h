#pragma once

#include "Battle/BattleState.h"

/** Pure Gen VII rules for taking another battler's form, shared by the move Transform and Imposter. */
class FBattleTransformRules
{
public:
	FBattleTransformRules() = delete;

	/** The move whose failure the battle text reports. */
	[[nodiscard]] static FMoveId GetTransformMoveId();

	/** Fails when either battler is already transformed or the target is behind a Substitute. */
	[[nodiscard]] static bool CanTransform(
		const FBattleBattlerState& User,
		const FBattleBattlerState& Target);

	/** A copied move has at most five PP, whatever its PP boosts were. */
	[[nodiscard]] static int32 GetCopiedPP(int32 BasePP);

	/**
	 * Gives User the form of Target: species, stats except HP, stages, moves, Ability, and Focus Energy.
	 * The caller owns the triggers of a changed Ability. Returns false, changing nothing, when a
	 * copied move is not in the catalog.
	 */
	[[nodiscard]] static bool TryApplyForm(
		const FBattleDefinitionCatalog& Catalog,
		const FBattleBattlerState& Target,
		uint64& NextConditionCreationOrdinal,
		FBattleBattlerState& User);
};

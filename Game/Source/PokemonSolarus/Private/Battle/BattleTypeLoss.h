#pragma once

#include "Battle/BattleDefinitions.h"

struct FBattleBattlerState;
struct FBattleEffectiveTypes;

/** Burn Up: the marker for a battler that burned its Fire type away, until it leaves the field. */
namespace BattleTypeLoss
{
	/** Burn Up's marker condition. */
	[[nodiscard]] FConditionId GetBurnedUpId();

	/** Burn Up's move ID, for the messages about it. */
	[[nodiscard]] FMoveId GetBurnUpMoveId();

	/** Whether the battler has the marker. */
	[[nodiscard]] bool HasBurnedUp(const FBattleBattlerState& Battler);

	/** Whether the move takes its own type away from its user. */
	[[nodiscard]] bool LosesMoveType(const FBattleMoveDefinition& Move);

	/** Whether a user with these types can use the move: such a move needs a user of its type. */
	[[nodiscard]] bool CanUse(const FBattleMoveDefinition& Move, const FBattleEffectiveTypes& UserTypes);

	/** Transform copies the target's current types: the marker is gained or lost with them. */
	void CopyMarker(
		const FBattleBattlerState& Target,
		uint64& NextConditionCreationOrdinal,
		FBattleBattlerState& User);

	/** Removes the Burn Up marker when a type-change move overwrites the battler's types. */
	void ClearMarker(FBattleBattlerState& Battler);
}

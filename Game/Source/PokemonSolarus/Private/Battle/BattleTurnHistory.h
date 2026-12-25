#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleEvent.h"

class FBattleDefinitionCatalog;
struct FBattleLockedActionState;

/** One hit of a move that took HP from a battler. */
struct FBattleReceivedHit
{
	FBattlerId AttackerId;
	/** Where the attacker stood when it hit; another battler may stand there now. */
	FActiveSlotId AttackerSlotId;
	int32 HPLost = 0;
};

/**
 * Read-only questions about what already happened this turn and last turn, answered from the
 * battle's published events and locked actions. Holds no state of its own, so a new turn needs
 * no reset; what happened to a battler before it last entered or left the field does not count.
 */
class FBattleTurnHistory
{
public:
	/** Views the ordered events of one battle at the given current turn. The events must outlive the view. */
	FBattleTurnHistory(TConstArrayView<FBattleEvent> InOrderedEvents, FTurnId InTurnId);

	/**
	 * Whether the battler has no action left to start this turn. False for a battler that
	 * entered this turn; a cancelled, denied, or Bag action counts as done.
	 */
	[[nodiscard]] bool HasNoActionLeft(
		TConstArrayView<FBattleLockedActionState> LockedActions,
		FBattlerId BattlerId,
		FTurnId EnteredActiveOnTurnId) const;

	/**
	 * Whether the battler lost HP to damage of any kind this turn. HP paid for a Substitute,
	 * Struggle's recoil, and damage a Substitute took do not count.
	 */
	[[nodiscard]] bool WasDamagedThisTurn(FBattlerId BattlerId) const;

	/** Whether a move hit by SourceId took HP from the battler this turn. */
	[[nodiscard]] bool WasHitThisTurn(FBattlerId BattlerId, FBattlerId SourceId) const;

	/** Whether any battler's move, an ally's included, took HP from the battler this turn. */
	[[nodiscard]] bool WasHitByMoveThisTurn(FBattlerId BattlerId) const;

	/**
	 * Finds the last hit this turn by an opponent's move of the category; of a multi-hit move only
	 * its last hit. Struggle is Physical, and a hit on the battler's Substitute does not count.
	 */
	[[nodiscard]] bool TryFindLastOpposingHit(
		FBattlerId BattlerId,
		EBattleMoveCategory Category,
		const FBattleDefinitionCatalog& Catalog,
		FBattleReceivedHit& OutHit) const;

	/** Finds the slot the battler last hit with the move since it entered; a Substitute counts. */
	[[nodiscard]] bool TryFindLastHitSlot(
		FBattlerId BattlerId,
		const FMoveId& MoveId,
		FActiveSlotId& OutSlotId) const;

	/**
	 * Whether the battler's Fight action last turn failed: it was stopped before the move, had no
	 * target, or its move had no effect. A recharge turn, a charging turn, and a move stopped only
	 * by Protect are not failures.
	 */
	[[nodiscard]] bool DidLastActionFail(
		FBattlerId BattlerId,
		const FBattleDefinitionCatalog& Catalog) const;

	/** Whether a battler of the trainer's party fainted last turn, end-of-turn effects included. */
	[[nodiscard]] bool DidPartyMemberFaintLastTurn(FTrainerId TrainerId) const;

	/**
	 * Whether the battler started any action other than CurrentActionId since it entered the field.
	 * A Bag action, a recharge turn, and an action that sleep or a flinch then stopped all count.
	 */
	[[nodiscard]] bool HasStartedEarlierAction(FBattlerId BattlerId, FActionId CurrentActionId) const;

	/**
	 * On how many turns in a row, ending last turn, the battler hit with the move, at most Cap.
	 * A hit on a Substitute counts; a turn without a hit or a field change ends the row.
	 */
	[[nodiscard]] int32 CountConsecutiveHitTurns(
		FBattlerId BattlerId,
		const FMoveId& MoveId,
		int32 Cap) const;

private:
	TConstArrayView<FBattleEvent> OrderedEvents;
	uint64 CurrentTurn = 0;
};

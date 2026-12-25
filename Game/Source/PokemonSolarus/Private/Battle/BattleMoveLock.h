#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

struct FBattleBattlerState;
struct FBattleDecisionRequestSpec;
struct FBattleMoveDefinition;

/**
 * The lock that forces a battler to repeat its last move, shared by the rampage moves
 * (Condition.Rampage) and Rollout (Condition.Rollout). Each keeps its own length and ending.
 */
class FBattleMoveLock
{
public:
	/** Returns the move the battler is locked into, if any. */
	[[nodiscard]] static bool TryGetLockedMove(const FBattleBattlerState& Battler, FMoveId& OutMoveId);

	/** Whether using this move now is a locked turn, which spends no PP. */
	[[nodiscard]] static bool IsLockedTurn(
		const FBattleBattlerState& Battler,
		const FBattleMoveDefinition& Move);

	/**
	 * End of turn: drops a lock that its holder never resolved this turn (it could not act) and
	 * re-arms a resolved one for the next turn.
	 */
	static void FinishTurn(FBattleBattlerState& InOutBattler);

	/** Leaves the slot as the move's only target; does nothing when the move cannot choose it. */
	static void KeepOnlyTarget(
		const FMoveId& MoveId,
		FActiveSlotId SlotId,
		FBattleDecisionRequestSpec& InOutSpec);
};

#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"
#include "Battle/BattleRandom.h"

struct FBattleBattlerState;

/** What one rampage use (or a locked turn the user never acted on) leaves behind. */
struct FBattleRampageUseResult
{
	/** The user stays locked into the move for another turn. */
	bool bHoldLock = false;
	/** Locked turns still owed when the lock holds. */
	int32 RemainingLockedTurns = 0;
	/** The lock ended on its final turn: the user becomes confused. */
	bool bConfuseUser = false;
};

/**
 * Gen VII rampage lock for RampageLock moves (Outrage, Thrash, Petal Dance), held as the
 * plain volatile Condition.Rampage. A first use that connects rolls 2-3 total turns; the
 * volatile's RemainingTurns counts the locked turns still owed and its LayerCount marks
 * that the lock was resolved this turn (1) so the end of turn can drop a lock the user
 * never acted on. The locked move is the holder's LastMoveId.
 */
class FBattleRampageRules
{
public:
	[[nodiscard]] static FConditionId GetConditionId();
	[[nodiscard]] static FDefinitionId GetDurationPurpose();

	/** Rolls the total rampage length (2 or 3) and returns the locked turns after the first use. */
	[[nodiscard]] static bool TryRollLockedTurns(
		const FBattleRandomContext& BaseContext,
		IBattleRandom& Random,
		int32& OutLockedTurns,
		FBattleRandomDraw& OutDraw);

	/**
	 * Resolves one locked turn. The final owed turn always ends the lock and confuses the
	 * user; an earlier turn holds the lock only when the move connected, else the lock ends
	 * without confusion.
	 */
	[[nodiscard]] static FBattleRampageUseResult ResolveLockedTurn(
		int32 RemainingLockedTurns,
		bool bConnected);

	/** Returns the move the battler is locked into, when it holds the rampage lock. */
	[[nodiscard]] static bool TryGetLockedMove(
		const FBattleBattlerState& Battler,
		FMoveId& OutMoveId);
};

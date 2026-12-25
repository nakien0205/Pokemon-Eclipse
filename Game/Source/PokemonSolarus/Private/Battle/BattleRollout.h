#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

struct FBattleBattlerState;

/** What one use of Rollout leaves behind. */
struct FBattleRolloutUseResult
{
	/** The user stays locked into the move for another turn. */
	bool bHoldLock = false;
	/** Locked turns still owed when the lock holds. */
	int32 RemainingLockedTurns = 0;
};

/**
 * Gen VII Rollout, held as the plain volatile Condition.Rollout: RemainingTurns counts the locked
 * turns still owed and LayerCount 1 marks a lock that was resolved this turn, as Condition.Rampage
 * does. Unlike a rampage the length is fixed, a missed turn ends it, and nothing follows the end.
 */
class FBattleRolloutRules
{
public:
	/** Turns in one full row, the first use included. */
	static constexpr int32 TotalTurns = 5;

	[[nodiscard]] static FConditionId GetConditionId();
	/** Marks a battler that used Defense Curl since it entered; doubles Rollout's power. */
	[[nodiscard]] static FConditionId GetDefenseCurlId();

	/** Resolves one use; RemainingLockedTurns is unset for a use without a lock. */
	[[nodiscard]] static FBattleRolloutUseResult ResolveUse(
		TOptional<int32> RemainingLockedTurns,
		bool bConnected);

	/** Turns of the current row that already hit: 0 without a lock, at most TotalTurns - 1. */
	[[nodiscard]] static int32 GetTurnsHit(const FBattleBattlerState& Battler);

	[[nodiscard]] static bool HasDefenseCurled(const FBattleBattlerState& Battler);
};

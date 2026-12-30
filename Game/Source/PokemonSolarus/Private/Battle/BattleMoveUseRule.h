#pragma once

#include "Battle/BattleDefinitions.h"

/** What a use rule may read about the battle, each fact read only by its own rule. */
struct FBattleMoveUseFacts
{
	/** The user started another action since it entered the field. */
	bool bUserStartedEarlierAction = false;
	/** The target still has a damaging move to start this turn and does not have to recharge. */
	bool bTargetReadyingAttack = false;
	/** A move's hit took HP from the user this turn. */
	bool bUserHitThisTurn = false;
	/** The user has at least one Stockpile layer. */
	bool bUserHasStockpile = false;
	/** The user has the Sleep major status (Snore). */
	bool bUserAsleep = false;
};

/** Pure Gen VII rules for moves that fail unless the battle meets a condition when they are used. */
class FBattleMoveUseRules
{
public:
	/** Whether the move may go ahead; false means that it fails. A move without a rule always may. */
	[[nodiscard]] static bool CanUse(EBattleMoveUseRule Rule, const FBattleMoveUseFacts& Facts);

	/**
	 * Whether the rule stops the move before it is used, so that no PP is spent and no target is
	 * found (Focus Punch). Every other rule fails the move after its PP is spent.
	 */
	[[nodiscard]] static bool IsCheckedBeforeUse(EBattleMoveUseRule Rule);

	/** Validates that the rule is known and sits on a damaging move that selects one opponent. */
	[[nodiscard]] static bool IsRuleShapeValid(const FBattleMoveDefinition& Move);
};

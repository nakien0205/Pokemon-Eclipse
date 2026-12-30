#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleStatStages.h"

/** Complete battle-local facts one power-rule resolution may read. */
struct POKEMONSOLARUS_API FBattleMovePowerFacts
{
	/** Effective Speed as the turn order uses it, without Trick Room. Read only by Speed rules. */
	int32 UserSpeed = 0;
	int32 TargetSpeed = 0;
	int32 UserCurrentHP = 0;
	int32 UserMaximumHP = 0;
	int32 TargetCurrentHP = 0;
	int32 TargetMaximumHP = 0;
	/** Sum of the battler's positive stages; see FBattleMovePowerRules::SumRaisedStages. */
	int32 UserRaisedStages = 0;
	int32 TargetRaisedStages = 0;
	/** Whether the user holds an item, even one whose effect is suppressed. */
	bool bUserHoldsItem = false;
	/** The target's major status, or an invalid ID. */
	FConditionId TargetMajorStatusId;
	/** Turn-history facts, each read only by its own rule; see FBattleTurnHistory. */
	bool bTargetAlreadyActed = false;
	bool bTargetDamagedThisTurn = false;
	bool bDamagedByTargetThisTurn = false;
	bool bLastMoveFailed = false;
	bool bPartyMemberFaintedLastTurn = false;
	/** Power picked by this use's one roll. Read only by RandomMagnitude, which needs at least 1. */
	int32 RolledPower = 0;
	/** Turns in a row, ending last turn, on which the user hit with this move. Read only by ConsecutiveHits. */
	int32 ConsecutiveHitTurns = 0;
	/** Turns of the current lock that already hit, 0 through 4. Read only by RolloutHits. */
	int32 RolloutTurnsHit = 0;
	/** Whether the user used Defense Curl since it entered the field. Read only by RolloutHits. */
	bool bUserDefenseCurled = false;
	/** Whether the target has a switch still to come this turn. Read only by DoubleIfTargetSwitchingOut. */
	bool bTargetSwitchingOut = false;
	/** User's current Stockpile layers (0 through 3). Read only by StockpileLayers. */
	int32 StockpileLayers = 0;
};

/** Pure Gen VII rules for moves whose power depends on the battle state. */
class POKEMONSOLARUS_API FBattleMovePowerRules
{
public:
	/** Highest power a move row may author. */
	static constexpr int32 MaximumAuthoredPower = 1000;
	/** Hits in a row after which ConsecutiveHits stops growing. */
	static constexpr int32 MaximumConsecutiveHitTurns = 2;

	/** Whether the rule computes the whole power, so the move row authors zero. */
	[[nodiscard]] static bool ComputesWholePower(EBattleMovePowerRule Rule);

	/** Whether the rule compares the two battlers' effective Speed. */
	[[nodiscard]] static bool ReadsSpeed(EBattleMovePowerRule Rule);

	/**
	 * Validates the authored power of any move: zero for status, direct-damage, and
	 * whole-power moves, and 1 through MaximumAuthoredPower for every other move.
	 */
	[[nodiscard]] static bool IsAuthoredPowerValid(const FBattleMoveDefinition& Move);

	/** Validates that a power rule is known and sits on a damaging move that uses the damage formula. */
	[[nodiscard]] static bool IsRuleShapeValid(const FBattleMoveDefinition& Move);

	/** Adds every stage above zero, accuracy and evasion included; lowered stages do not count. */
	[[nodiscard]] static int32 SumRaisedStages(const FBattleStatStages& Stages);

	/** Resolves the move's power, always at least one. A move without a rule keeps its authored power. */
	[[nodiscard]] static bool TryResolvePower(
		const FBattleMoveDefinition& Move,
		const FBattleMovePowerFacts& Facts,
		int32& OutPower);

	/**
	 * Power for estimates made without battle facts: equal Speed, full HP, no raised
	 * stages, no major status, a held item, no turn history, and an average Magnitude roll.
	 * StockpileLayers has no neutral power and returns 0; its callers must read the real layers.
	 */
	[[nodiscard]] static int32 GetNeutralPower(const FBattleMoveDefinition& Move);
};

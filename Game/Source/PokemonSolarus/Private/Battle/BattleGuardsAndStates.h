#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"

struct FBattleBattlerState;
struct FBattleConditionState;

/** Pure rules and IDs for Batch 28 guards and next-move states. */
namespace BattleGuardsAndStates
{
	/** Marker volatile set by Rage; cleared when the holder moves or leaves the field. */
	[[nodiscard]] POKEMONSOLARUS_API FConditionId GetRageId();

	/** Marker volatile set by Destiny Bond; cleared on next move commit/abort or switch-out. */
	[[nodiscard]] POKEMONSOLARUS_API FConditionId GetDestinyBondId();

	/** Marker volatile set by Grudge; cleared before the holder moves or leaves the field. */
	[[nodiscard]] POKEMONSOLARUS_API FConditionId GetGrudgeId();

	/** Marker volatile set by Charge; doubles next Electric move power and clears on next move. */
	[[nodiscard]] POKEMONSOLARUS_API FConditionId GetChargeId();

	/** Move ID of Charge (re-using Charge keeps the Charge volatile alive). */
	[[nodiscard]] POKEMONSOLARUS_API FMoveId GetChargeMoveId();

	/** Move ID of Destiny Bond (consecutive use fails and removes Destiny Bond). */
	[[nodiscard]] POKEMONSOLARUS_API FMoveId GetDestinyBondMoveId();

	/** Q12 base-power multiplier applied by Charge to Electric moves (2x). */
	[[nodiscard]] constexpr int32 GetChargePowerModifierQ12() { return 8192; }

	[[nodiscard]] POKEMONSOLARUS_API bool HasRage(const FBattleBattlerState& Battler);
	[[nodiscard]] POKEMONSOLARUS_API bool HasDestinyBond(const FBattleBattlerState& Battler);
	[[nodiscard]] POKEMONSOLARUS_API bool HasGrudge(const FBattleBattlerState& Battler);
	[[nodiscard]] POKEMONSOLARUS_API bool HasCharge(const FBattleBattlerState& Battler);
	[[nodiscard]] POKEMONSOLARUS_API bool HasEndure(const FBattleBattlerState& Battler);
	[[nodiscard]] POKEMONSOLARUS_API bool HasLaserFocus(const FBattleBattlerState& Battler);

	/** Whether reusing ConditionId refreshes its state instead of failing as AlreadyPresent. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsRefreshableVolatile(const FConditionId& ConditionId);

	/** Whether reusing ConditionId while active fails and clears the existing state (Destiny Bond). */
	[[nodiscard]] POKEMONSOLARUS_API bool IsConsecutiveFailingVolatile(const FConditionId& ConditionId);

	/** Whether ConditionId is a one-turn side guard (Quick Guard or Wide Guard). */
	[[nodiscard]] POKEMONSOLARUS_API bool IsGuardSideCondition(const FConditionId& ConditionId);

	/** Whether Charge doubles this move's base power. */
	[[nodiscard]] POKEMONSOLARUS_API bool ShouldApplyChargePowerBoost(
		const FBattleBattlerState& User,
		EPokemonType MoveType,
		bool bTypelessOrStruggle);

	/** Whether Endure keeps the holder at 1 HP against this direct move hit. */
	[[nodiscard]] POKEMONSOLARUS_API bool ShouldEndurePreventKnockout(
		bool bEndureActive,
		bool bDirectMoveDamageHit,
		int32 CurrentHP,
		int32 IncomingDamage);

	/** Clears Rage and Grudge when the holder begins its pre-move check. */
	POKEMONSOLARUS_API void ClearPreMoveVolatiles(FBattleBattlerState& Battler);

	/** Clears Destiny Bond (and Charge for moves other than Charge) when an action is canceled. */
	POKEMONSOLARUS_API void ClearAbortedMoveVolatiles(
		FBattleBattlerState& Battler,
		const FMoveId& MoveId);

	/** Clears Rage, Grudge, Destiny Bond, and Charge when the holder refuses its order (obedience). */
	POKEMONSOLARUS_API void ClearRefusedActionVolatiles(TArray<FBattleConditionState>& Volatiles);

	/** Clears Destiny Bond when the holder commits to any move other than Destiny Bond. */
	POKEMONSOLARUS_API void ClearCommittedMoveVolatiles(
		FBattleBattlerState& Battler,
		const FMoveId& MoveId);

	/** Clears Charge after the holder finishes any move other than Charge. */
	POKEMONSOLARUS_API void ClearPostMoveCharge(
		FBattleBattlerState& Battler,
		const FMoveId& MoveId);
}

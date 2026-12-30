#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"

struct FBattleActivePositionState;
struct FBattleBattlerState;
struct FBattleEffectiveTypes;

/** Pure Gen VII rules and authoring checks for Batch 29 sleep and countdown moves. */
namespace BattleSleepAndCountdowns
{
	/** True when Move carries the Curse effect kind. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsCurseMove(const FBattleMoveDefinition& Move);

	/** True when Move carries the PerishSong effect kind. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsPerishSongMove(const FBattleMoveDefinition& Move);

	/** True when Move carries the UsableWhileAsleep trait (Snore). */
	[[nodiscard]] POKEMONSOLARUS_API bool IsUsableWhileAsleep(const FBattleMoveDefinition& Move);

	/** True when Move carries the UproarLock trait (Uproar). */
	[[nodiscard]] POKEMONSOLARUS_API bool IsUproarMove(const FBattleMoveDefinition& Move);

	/** True when either effective type is Ghost. */
	[[nodiscard]] POKEMONSOLARUS_API bool HasGhostType(const FBattleEffectiveTypes& Types);

	/** Curse targets Self for non-Ghost users and Move.TargetClass (SelectedOtherBattler) for Ghost users. */
	[[nodiscard]] POKEMONSOLARUS_API EBattleTargetClass ResolveMoveTargetClass(
		const FBattleMoveDefinition& Move,
		const FBattleEffectiveTypes& UserTypes);

	/** HP cost paid by a Ghost user of Curse: floor(UserMaxHP / 2), at least 1 when positive. */
	[[nodiscard]] POKEMONSOLARUS_API int32 GetGhostCurseHPCost(int32 UserMaxHP);

	/** True when any living active battler holds Condition.Uproar. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsUproarActive(
		TConstArrayView<FBattleActivePositionState> ActivePositions,
		TConstArrayView<FBattleBattlerState> Battlers);

	/** Validates Batch 29 effect kinds and traits on one move definition. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);

	/** True when the move requires Condition.Curse to exist as a Volatile condition. */
	[[nodiscard]] POKEMONSOLARUS_API bool RequiresCurseCondition(const FBattleMoveDefinition& Move);

	/** True when the move requires Condition.PerishSong to exist as a Volatile condition. */
	[[nodiscard]] POKEMONSOLARUS_API bool RequiresPerishSongCondition(const FBattleMoveDefinition& Move);

	/** True when the move requires Condition.Uproar to exist as a Volatile condition. */
	[[nodiscard]] POKEMONSOLARUS_API bool RequiresUproarCondition(const FBattleMoveDefinition& Move);
}

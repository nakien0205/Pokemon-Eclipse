#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"

struct FBattleBattlerState;
struct FBattleObservedBattler;

/** Pure hit-control, identification, Lock-On, airborne volatile, and Gravity move rules. */
namespace BattleHitControl
{
	/** Marker volatile applied by Foresight and Odor Sleuth. */
	[[nodiscard]] POKEMONSOLARUS_API FConditionId GetForesightId();

	/** Marker volatile applied by Miracle Eye. */
	[[nodiscard]] POKEMONSOLARUS_API FConditionId GetMiracleEyeId();

	/** Whether ConditionId is either Foresight or Miracle Eye. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsIdentificationCondition(const FConditionId& ConditionId);

	/** Whether Battler carries Condition.Foresight. */
	[[nodiscard]] POKEMONSOLARUS_API bool HasForesight(const FBattleBattlerState& Battler);

	/** Whether Battler carries Condition.MiracleEye. */
	[[nodiscard]] POKEMONSOLARUS_API bool HasMiracleEye(const FBattleBattlerState& Battler);

	/** Foresight/Odor Sleuth and Miracle Eye are mutually exclusive on the same target. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsIdentificationBlocked(
		const FBattleBattlerState& Battler,
		const FConditionId& RequestedConditionId);

	/** Whether Target's Foresight lets MoveType ignore Ghost immunity (Normal or Fighting). */
	[[nodiscard]] POKEMONSOLARUS_API bool IgnoresGhostImmunity(
		const FBattleBattlerState& Target,
		EPokemonType MoveType);

	/** The same Foresight rule, read from an observer's view of Target. */
	[[nodiscard]] POKEMONSOLARUS_API bool IgnoresGhostImmunity(
		const FBattleObservedBattler& Target,
		EPokemonType MoveType);

	/** Whether Target's Miracle Eye lets MoveType ignore Dark immunity (Psychic). */
	[[nodiscard]] POKEMONSOLARUS_API bool IgnoresDarkImmunity(
		const FBattleBattlerState& Target,
		EPokemonType MoveType);

	/** The same Miracle Eye rule, read from an observer's view of Target. */
	[[nodiscard]] POKEMONSOLARUS_API bool IgnoresDarkImmunity(
		const FBattleObservedBattler& Target,
		EPokemonType MoveType);

	/** Whether positive evasion stages are ignored against Target (Foresight or Miracle Eye). */
	[[nodiscard]] POKEMONSOLARUS_API bool IgnoresPositiveEvasion(const FBattleBattlerState& Target);

	/** Whether User holds an active Lock-On / Mind Reader volatile targeting TargetBattlerId. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsLockedOnto(
		const FBattleBattlerState& User,
		FBattlerId TargetBattlerId);

	/** Whether Battler is kept airborne by Magnet Rise or Telekinesis. */
	[[nodiscard]] POKEMONSOLARUS_API bool HasAirborneVolatile(const FBattleBattlerState& Battler);

	/** Whether Battler is floating under Telekinesis. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsTelekinesisActive(const FBattleBattlerState& Battler);

	/** Whether SpeciesFormId is inherently immune to Telekinesis (Diglett or Dugtrio). */
	[[nodiscard]] POKEMONSOLARUS_API bool IsTelekinesisImmuneSpecies(const FSpeciesFormId& SpeciesFormId);

	/** Whether Move carries the GravityBanned trait. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsGravityBannedMove(const FBattleMoveDefinition& Move);

	/** Validates authoring rules for moves containing EBattleMoveEffectKind::LockOnTarget. */
	[[nodiscard]] POKEMONSOLARUS_API bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
}

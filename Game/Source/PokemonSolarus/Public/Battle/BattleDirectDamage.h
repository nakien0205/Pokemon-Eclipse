#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"

/** Damage source that bypasses the staged stat, type-multiplier, and critical formula. */
enum class EBattleDirectDamageKind : uint8
{
	/** The descriptor uses the ordinary final-damage calculator. */
	None = 0,
	FixedAmount = 1,
	UserLevel = 2,
	TargetCurrentHPFraction = 3,
	OneHitKnockOut = 4,
	/** Counter: a multiple of the HP lost to the last Physical hit by an opponent this turn. */
	ReturnPhysical = 5,
	/** Mirror Coat: the same for Special hits. */
	ReturnSpecial = 6,
	/** More than one direct-damage flag is authored on the same descriptor. */
	Invalid = 255
};

/** Complete battle-local facts read by one direct-damage resolution. */
struct POKEMONSOLARUS_API FBattleDirectDamageFacts
{
	int32 UserLevel = 0;
	int32 TargetLevel = 0;
	int32 TargetCurrentHP = 0;
	int32 TargetMaximumHP = 0;
	/** HP the user lost to the hit it returns. Read only by the return kinds, which need at least 1. */
	int32 ReturnedHPLoss = 0;
};

/**
 * Pure Gen VII rules for moves whose damage ignores the damage formula:
 * fixed amounts, user-level damage, current-HP fractions, and one-hit knockouts.
 */
class POKEMONSOLARUS_API FBattleDirectDamageRules
{
public:
	/** Highest numeric accuracy accepted by the hit resolver. */
	static constexpr int32 MaximumAccuracy = 100;

	/** Classifies one descriptor by its authored direct-damage flag. */
	[[nodiscard]] static EBattleDirectDamageKind GetKind(
		const FBattleMoveEffectDescriptor& Effect);

	/** Classifies a move by its Damage descriptor; None when it has no direct-damage flag. */
	[[nodiscard]] static EBattleDirectDamageKind GetMoveKind(
		const FBattleMoveDefinition& Move);

	/** Returns the move's direct-damage Damage descriptor, or null. */
	[[nodiscard]] static const FBattleMoveEffectDescriptor* FindEffect(
		const FBattleMoveDefinition& Move);

	/**
	 * Validates direct-damage authoring. A move without direct-damage flags is valid here.
	 * A direct-damage move has zero power, one flagged Damage descriptor with a matching
	 * magnitude, no multi-hit descriptor, and no fixed critical rule.
	 */
	[[nodiscard]] static bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);

	/** Returns whether the kind gives back damage the user took (Counter, Mirror Coat). */
	[[nodiscard]] static bool ReturnsDamage(EBattleDirectDamageKind Kind);

	/** Returns whether a one-hit knockout cannot affect a higher-level target. */
	[[nodiscard]] static bool IsOneHitKnockOutBlockedByLevel(
		const FBattleDirectDamageFacts& Facts);

	/**
	 * Resolves one-hit knockout accuracy as the authored accuracy plus the level
	 * advantage, capped at MaximumAccuracy. Fails when the level gate blocks the move.
	 */
	[[nodiscard]] static bool TryResolveOneHitKnockOutAccuracy(
		int32 AuthoredAccuracy,
		const FBattleDirectDamageFacts& Facts,
		int32& OutAccuracy);

	/** Resolves the requested HP removal for one direct-damage hit; always at least one. */
	[[nodiscard]] static bool TryResolveDamage(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleDirectDamageFacts& Facts,
		int32& OutDamage);
};

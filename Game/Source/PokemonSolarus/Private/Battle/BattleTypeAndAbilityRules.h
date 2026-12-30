#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"

class FBattleTypeChart;
struct FBattleEffectiveTypes;

/**
 * Pure Gen VII rules for Batch 30 type- and Ability-changing moves:
 * Soak, Reflect Type, Conversion, Conversion 2, Camouflage, Worry Seed, Gastro Acid, and Role Play.
 */
namespace BattleTypeAndAbilityRules
{
	/** RNG purpose for Conversion 2's type pick when multiple candidate types resist or are immune. */
	[[nodiscard]] FDefinitionId GetConversion2RulePurpose();

	/** Camouflage type from active terrain; without terrain, always Normal (owner decision). */
	[[nodiscard]] EPokemonType ResolveCamouflageType(const FConditionId& TerrainId);

	/**
	 * Collects every known type in canonical enum order that resists or is immune to AttackingType
	 * and that the user does not already possess. Returns false on invalid chart or AttackingType.
	 */
	[[nodiscard]] bool TryCollectConversion2Candidates(
		const FBattleTypeChart& TypeChart,
		EPokemonType AttackingType,
		const FBattleEffectiveTypes& UserTypes,
		TArray<EPokemonType>& OutCandidates);

	/** Whether Gastro Acid (and Worry Seed / Role Play user check) may suppress this Ability (Gen VII cantsuppress). */
	[[nodiscard]] bool CanSuppressAbility(const FAbilityId& AbilityId);

	/** Whether Worry Seed may replace the target's Ability with Insomnia. */
	[[nodiscard]] bool CanWorrySeedTarget(const FAbilityId& TargetAbilityId);

	/** Whether Role Play allows a user with UserAbilityId to copy TargetAbilityId (Gen VII failroleplay). */
	[[nodiscard]] bool CanRolePlay(
		const FAbilityId& UserAbilityId,
		const FAbilityId& TargetAbilityId);

	/** Whether EffectKind is one of the eight Batch 30 type/Ability effect kinds. */
	[[nodiscard]] bool IsTypeOrAbilityEffectKind(EBattleMoveEffectKind Kind);

	/** Validates authoring constraints for any move using a Batch 30 type/Ability effect kind. */
	[[nodiscard]] bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
}

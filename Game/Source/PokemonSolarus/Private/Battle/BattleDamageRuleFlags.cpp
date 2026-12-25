#include "BattleDamageRuleFlags.h"

#include "Battle/BattleDirectDamage.h"

namespace BattleDamageRuleFlagsPrivate
{
	bool IsDamageEffectValid(const FBattleMoveDefinition& Move, const FBattleMoveEffectDescriptor& Effect)
	{
		constexpr EBattleMoveEffectFlags FormulaFlags = EBattleMoveEffectFlags::IgnoresTargetStages
			| EBattleMoveEffectFlags::UsesTargetDefense
			| EBattleMoveEffectFlags::LeavesTargetAtOneHP
			| EBattleMoveEffectFlags::SuperEffectiveAgainstWater;
		const EBattleDirectDamageKind DirectKind = FBattleDirectDamageRules::GetKind(Effect);
		return Effect.Kind == EBattleMoveEffectKind::Damage
			&& Move.Category != EBattleMoveCategory::Status
			&& (!EnumHasAnyFlags(Effect.Flags, FormulaFlags) || DirectKind == EBattleDirectDamageKind::None)
			&& (!EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::UsesTargetDefense)
				|| Move.Category == EBattleMoveCategory::Special)
			&& (!EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::OneHitKnockOutFavorsOwnType)
				|| DirectKind == EBattleDirectDamageKind::OneHitKnockOut);
	}

	bool IsFaintGatedEffectValid(const FBattleMoveDefinition& Move, const int32 Index)
	{
		const FBattleMoveEffectDescriptor& Effect = Move.Effects[Index];
		const int32 DamageIndex = Move.Effects.IndexOfByPredicate(
			[](const FBattleMoveEffectDescriptor& Candidate)
			{
				return Candidate.Kind == EBattleMoveEffectKind::Damage;
			});
		return Effect.Kind == EBattleMoveEffectKind::ModifyStatStage
			&& Effect.Target == EBattleEffectTarget::User
			&& Effect.ChanceNumerator == 1 && Effect.ChanceDenominator == 1
			&& DamageIndex != INDEX_NONE && DamageIndex < Index;
	}
}

bool BattleDamageRuleFlags::HasDamageFlag(
	const FBattleMoveDefinition& Move,
	const EBattleMoveEffectFlags Flag)
{
	return Move.Effects.ContainsByPredicate(
		[Flag](const FBattleMoveEffectDescriptor& Effect)
		{
			return Effect.Kind == EBattleMoveEffectKind::Damage && EnumHasAllFlags(Effect.Flags, Flag);
		});
}

EBattleMoveCategory BattleDamageRuleFlags::GetDefendingCategory(const FBattleMoveDefinition& Move)
{
	return HasDamageFlag(Move, EBattleMoveEffectFlags::UsesTargetDefense)
		? EBattleMoveCategory::Physical : Move.Category;
}

bool BattleDamageRuleFlags::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	using namespace BattleDamageRuleFlagsPrivate;
	for (int32 Index = 0; Index < Move.Effects.Num(); ++Index)
	{
		const FBattleMoveEffectDescriptor& Effect = Move.Effects[Index];
		if ((static_cast<uint32>(Effect.Flags) & DamageEffectFlags) != 0
			&& !IsDamageEffectValid(Move, Effect))
		{
			return false;
		}
		if (EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::OnlyIfTargetFainted)
			&& !IsFaintGatedEffectValid(Move, Index))
		{
			return false;
		}
	}
	return true;
}

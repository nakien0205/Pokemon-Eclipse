#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleVolatile.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryGetSecondaryChanceNumerator(
		const FBattleMoveEffectDescriptor& Effect,
		int32& OutNumerator)
	{
		OutNumerator = Effect.ChanceNumerator;
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User != nullptr)
		{
			OutNumerator = FBattleAbilityRules::GetSereneGraceChanceNumerator(
				User->AbilityId, User->bAbilitySuppressed,
				Effect.ChanceNumerator, Effect.ChanceDenominator);
		}
		return true;
	}

	bool FStateExecutionContext::TryGetForcedMultiHitCount(
		const FBattleMoveEffectDescriptor& MultiHit,
		int32& OutCount)
	{
		OutCount = 0;
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User != nullptr)
		{
			OutCount = FBattleAbilityRules::GetSkillLinkHitCount(
				User->AbilityId, User->bAbilitySuppressed,
				MultiHit.MinimumCount, MultiHit.MaximumCount);
		}
		return true;
	}

	bool FStateExecutionContext::TryGetAddedSecondaryEffect(
		const FBattleMoveDefinition& Move,
		TOptional<FBattleMoveEffectDescriptor>& OutEffect) const
	{
		OutEffect.Reset();
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User == nullptr)
		{
			return false;
		}
		bool bCanFlinch = false;
		bool bMultiHit = false;
		int32 LastOrder = 0;
		for (const FBattleMoveEffectDescriptor& Effect : Move.Effects)
		{
			bCanFlinch |= Effect.Kind == EBattleMoveEffectKind::ApplyCondition
				&& Effect.ConditionId == FBattleVolatileRules::GetFlinchId();
			bMultiHit |= Effect.Kind == EBattleMoveEffectKind::MultiHit;
			LastOrder = FMath::Max(LastOrder, Effect.Order);
		}
		if (!FBattleAbilityRules::ShouldStenchAddFlinch(
				User->AbilityId, User->bAbilitySuppressed,
				Move.Category != EBattleMoveCategory::Status, bCanFlinch))
		{
			return true;
		}
		FBattleMoveEffectDescriptor Flinch;
		Flinch.Order = LastOrder + 1;
		Flinch.Kind = EBattleMoveEffectKind::ApplyCondition;
		Flinch.Target = EBattleEffectTarget::ResolvedTarget;
		Flinch.ConditionId = FBattleVolatileRules::GetFlinchId();
		Flinch.ChanceNumerator = FBattleAbilityRules::GetStenchFlinchPercent();
		Flinch.ChanceDenominator = 100;
		if (bMultiHit)
		{
			Flinch.Flags = EBattleMoveEffectFlags::PerHit;
		}
		OutEffect = Flinch;
		return true;
	}

	bool FStateExecutionContext::IsSecondaryRemovedBySheerForce(
		const FBattleMoveEffectDescriptor& Effect) const
	{
		const bool bSecondary = Effect.ChanceDenominator == 100
			&& Effect.ChanceNumerator >= 1 && Effect.ChanceNumerator <= 100;
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		return User != nullptr && FBattleAbilityRules::ShouldSheerForceRemoveSecondary(
			User->AbilityId, User->bAbilitySuppressed, bSecondary);
	}
}

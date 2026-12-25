#include "BattleEffectExecutorContext.h"

#include "Battle/BattleMajorStatus.h"

// Tri Attack: after the one 20% roll, an even pick of burn, paralysis, or freeze.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryPickRandomMajorStatus(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		TOptional<FBattleMoveEffectDescriptor>& OutStatusEffect)
	{
		OutStatusEffect.Reset();
		const FBattleBattlerState* Battler = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindBattler(Target.GetBattler().BattlerId) : nullptr;
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		if (Battler == nullptr
			|| !FDefinitionId::TryCreate(
				FName(TEXT("Rule.SecondaryStatusPick")), RandomContext.RulePurpose))
		{
			return false;
		}
		const FConditionId Choices[] = {
			FBattleMajorStatusRules::GetBurnId(),
			FBattleMajorStatusRules::GetParalysisId(),
			FBattleMajorStatusRules::GetFreezeId()};
		FBattleRandomDraw Draw;
		if (!Random.TryDrawUniform(0, UE_ARRAY_COUNT(Choices) - 1, RandomContext, Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return false;
		}
		if (!TryAppendRandomDraw(Target, Draw))
		{
			return false;
		}

		FBattleMoveEffectDescriptor StatusEffect = Effect;
		StatusEffect.Kind = EBattleMoveEffectKind::ApplyCondition;
		StatusEffect.ConditionId = Choices[Draw.Result];
		StatusEffect.ChanceNumerator = 1;
		StatusEffect.ChanceDenominator = 1;
		// A status that cannot apply is dropped here, so the move never reports a failure for it.
		EBattleEffectExecutionOutcome Eligibility = EBattleEffectExecutionOutcome::Invalid;
		bool bPreventedByAbility = false;
		if (!TryEvaluateMajorStatusEligibility(
				StatusEffect.ConditionId, Target, Request.UserSlotId.GetSide(),
				MoveInfiltrates(*Request.Move), ShouldIgnoreLevitateForCurrentMove(*Battler),
				Eligibility, false, false)
			|| !TryPreventStatusAbilityEffect(StatusEffect, Target, false, bPreventedByAbility))
		{
			return false;
		}
		if (Eligibility == EBattleEffectExecutionOutcome::Applied && !bPreventedByAbility)
		{
			OutStatusEffect = MoveTemp(StatusEffect);
		}
		return true;
	}
}

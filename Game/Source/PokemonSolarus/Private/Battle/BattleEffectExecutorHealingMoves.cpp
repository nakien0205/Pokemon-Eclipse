#include "BattleEffectExecutorContext.h"

#include "Battle/BattleState.h"
#include "BattleHealingMoveRules.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryAdjustHealAmount(
		const FBattleMoveEffectDescriptor& Effect,
		const int32 MaximumHP,
		int32& InOutHeal)
	{
		if (EnumHasAllFlags(Effect.Flags, EBattleMoveEffectFlags::ScalesWithWeather))
		{
			InOutHeal = FBattleHealingMoveRules::GetWeatherHealAmount(MaximumHP, GetWeatherId());
		}
		return true;
	}

	bool FStateExecutionContext::TryResolveStageChange(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		int32& OutStages)
	{
		OutStages = Effect.MagnitudeNumerator;
		if (!EnumHasAllFlags(Effect.Flags, EBattleMoveEffectFlags::DoubledInSun))
		{
			return true;
		}
		const FBattleActivePositionState* Active = FindActiveForBattler(
			Target.GetBattler().BattlerId);
		bool bSunEffective = false;
		if (Active == nullptr || !TryIsSunEffectiveFor(*Active, bSunEffective))
		{
			return false;
		}
		OutStages = FBattleHealingMoveRules::GetSunBoostedStageChange(OutStages, bSunEffective);
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::TrackPreviousEffect(
		const FBattleEffectHookResult& Result)
	{
		bPreviousEffectApplied = Result.Outcome == EBattleEffectExecutionOutcome::Applied
			&& Result.bStateMutated;
		return Result;
	}

	bool FStateExecutionContext::IsGatedByFailedPreviousEffect(
		const FBattleMoveEffectDescriptor& Effect) const
	{
		return EnumHasAllFlags(Effect.Flags, EBattleMoveEffectFlags::RequiresPreviousEffect)
			&& !bPreviousEffectApplied;
	}
}

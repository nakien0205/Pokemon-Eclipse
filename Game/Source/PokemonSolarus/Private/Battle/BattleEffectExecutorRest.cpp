#include "BattleEffectExecutorContext.h"

#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"

namespace BattleEffectExecutorRestPrivate
{
	/** Counted like every sleep: two missed turns, then the user wakes and acts. */
	constexpr int32 SleepTurns = 3;

	FBattleMoveEffectDescriptor MakeSleepApplication()
	{
		FBattleMoveEffectDescriptor Sleep;
		Sleep.Kind = EBattleMoveEffectKind::ApplyCondition;
		Sleep.Target = EBattleEffectTarget::User;
		Sleep.ConditionId = FBattleMajorStatusRules::GetSleepId();
		return Sleep;
	}
}

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::CheckRest(
		const FBattleResolvedTarget& Target,
		const FBattleBattlerState& Battler)
	{
		if (Battler.MajorStatusId == FBattleMajorStatusRules::GetSleepId())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Battler.CurrentHP >= Battler.PermanentStats.MaxHP)
		{
			FBattleEffectHookResult Result = Outcome(EBattleEffectExecutionOutcome::Capped);
			Result.NumericBefore = Battler.CurrentHP;
			Result.NumericAfter = Battler.CurrentHP;
			Result.NumericDelta = 0;
			Result.bCapped = true;
			return Result;
		}
		EBattleEffectExecutionOutcome SleepOutcome = EBattleEffectExecutionOutcome::Invalid;
		bool bPreventedByAbility = false;
		if (!TryEvaluateMajorStatusEligibility(
				FBattleMajorStatusRules::GetSleepId(), Target,
				Request.UserSlotId.GetSide(), false, false, SleepOutcome, true)
			|| (SleepOutcome == EBattleEffectExecutionOutcome::Applied
				&& !TryPreventStatusAbilityEffect(
					BattleEffectExecutorRestPrivate::MakeSleepApplication(),
					Target, true, bPreventedByAbility)))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (bPreventedByAbility)
		{
			FBattleEffectHookResult Result = Outcome(EBattleEffectExecutionOutcome::Prevented);
			Result.RuleId = Battler.AbilityId.GetDefinitionId();
			return Result;
		}
		return Outcome(SleepOutcome);
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyRest(const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* Battler = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId)
			: nullptr;
		if (Battler == nullptr
			|| (Battler->MajorStatusId.IsValid() && !TryCureMajorStatusByMove(*Battler)))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleTriggerSubject Owner;
		EBattleTriggerError TriggerError = EBattleTriggerError::None;
		if (!FBattleTriggerSubject::TryCreateBattler(Battler->BattlerId, Owner)
			|| !FBattleMajorStatusRules::TryRegisterTriggers(
				TriggerFramework,
				FBattleMajorStatusRules::GetSleepId(),
				Owner,
				BattleEffectExecutorRestPrivate::SleepTurns,
				TriggerError))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		DrainTriggerOutputs();
		Battler->MajorStatusId = FBattleMajorStatusRules::GetSleepId();
		if (!TryAppendMoveStatusEvent(*Battler, Battler->MajorStatusId, true))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}
}

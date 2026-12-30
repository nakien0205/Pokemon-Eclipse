#include "BattleEffectExecutorContext.h"

#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

namespace BattleEffectExecutorStatusCurePrivate
{
	/** Refresh does not cure sleep or freeze. */
	bool IsCuredOnUser(const FConditionId& StatusId)
	{
		return StatusId.IsValid()
			&& StatusId != FBattleMajorStatusRules::GetSleepId()
			&& StatusId != FBattleMajorStatusRules::GetFreezeId();
	}
}

namespace BattleEffectExecutorPrivate
{
	TArray<FBattlerId> FStateExecutionContext::FindStatusCureTargets(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target) const
	{
		TArray<FBattlerId> Cured;
		if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
		{
			const FBattleBattlerState* Battler = FindBattler(Target.GetBattler().BattlerId);
			if (Battler != nullptr
				&& BattleEffectExecutorStatusCurePrivate::IsCuredOnUser(Battler->MajorStatusId))
			{
				Cured.Add(Battler->BattlerId);
			}
			return Cured;
		}
		if (Target.GetKind() != EBattleResolvedTargetKind::Side)
		{
			return Cured;
		}
		for (const FBattleBattlerState& Battler : Battlers)
		{
			const FBattleTrainerState* Trainer = State.FindTrainer(Battler.TrainerId);
			if (Trainer == nullptr || Trainer->Side != Target.GetSide()
				|| !Battler.MajorStatusId.IsValid()
				|| Battler.CurrentHP <= 0 || Battler.bFainted
				|| Battler.bCaptured || Battler.bRemoved || Battler.bEgg)
			{
				continue;
			}
			const bool bShieldedAlly = Battler.BattlerId != Request.UserBattlerId
				&& HasVolatile(Battler, FBattleVolatileRules::GetSubstituteId())
				&& !MoveBypassesSubstitute(*Request.Move, &Effect);
			if (!bShieldedAlly)
			{
				Cured.Add(Battler.BattlerId);
			}
		}
		return Cured;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyStatusCure(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		const TArray<FBattlerId> CureTargets = FindStatusCureTargets(Effect, Target);
		if (CureTargets.IsEmpty())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		for (const FBattlerId BattlerId : CureTargets)
		{
			FBattleBattlerState* Battler = FindMutableBattler(BattlerId);
			if (Battler == nullptr || !TryCureMajorStatusByMove(*Battler))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	bool FStateExecutionContext::TryCureMajorStatusByMove(FBattleBattlerState& Battler)
	{
		const FConditionId RemovedStatus = Battler.MajorStatusId;
		if (!TryCleanupCanonicalStatus(Battler)
			|| (RemovedStatus == FBattleMajorStatusRules::GetSleepId()
				&& !TryClearNightmareVolatile(Battler)))
		{
			return false;
		}
		Battler.MajorStatusId = FConditionId();
		return TryAppendMoveStatusEvent(Battler, RemovedStatus, false);
	}

	bool FStateExecutionContext::TryAppendMoveStatusEvent(
		const FBattleBattlerState& Battler,
		const FConditionId& StatusId,
		const bool bGained)
	{
		if (ExecutionResult == nullptr)
		{
			return false;
		}
		const FBattleActivePositionState* Active = FindActiveForBattler(Battler.BattlerId);
		FBattleEventTarget EventTarget;
		EventTarget.TrainerId = Battler.TrainerId;
		EventTarget.BattlerId = Battler.BattlerId;
		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		if (Active != nullptr && Active->bAvailable)
		{
			EventTarget.ActiveSlotId = Active->ActiveSlotId;
		}
		else
		{
			Event.OwningTrainerOnlyId = Battler.TrainerId;
		}
		Event.Type = EBattleEventType::StatusChanged;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(MoveTemp(EventTarget));
		Event.AffectedConditionId = StatusId;
		Event.NumericBefore = bGained ? 0 : 1;
		Event.NumericAfter = bGained ? 1 : 0;
		Event.NumericDelta = bGained ? 1 : -1;
		return true;
	}
}

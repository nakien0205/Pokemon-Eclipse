#include "BattleEffectExecutorContext.h"

#include "Battle/BattleState.h"
#include "BattleStockpile.h"

namespace BattleEffectExecutorStockpilePrivate
{
	bool IsLivingActiveBattler(const FBattleBattlerState* Battler)
	{
		return Battler != nullptr
			&& Battler->CurrentHP > 0
			&& !Battler->bFainted
			&& !Battler->bCaptured
			&& !Battler->bRemoved;
	}

	FBattleConditionState* FindMutableStockpile(FBattleBattlerState& Battler)
	{
		const FConditionId StockpileId = FBattleStockpileRules::GetConditionId();
		return Battler.Volatiles.FindByPredicate(
			[StockpileId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == StockpileId;
			});
	}

	FBattleEventSource MakeConditionSource(
		const FBattleBattlerState& User,
		const FActiveSlotId SlotId,
		const FConditionId& ConditionId)
	{
		FBattleEventSource Source;
		Source.TrainerId = User.TrainerId;
		Source.BattlerId = User.BattlerId;
		Source.ActiveSlotId = SlotId;
		Source.DefinitionId = ConditionId.GetDefinitionId();
		return Source;
	}

	void AppendEvent(
		FBattleEffectExecutionResult& Result,
		const EBattleEventType Type,
		const EBattleEventCause Cause,
		const EBattleEffectExecutionOutcome Outcome,
		const FBattleEventTarget& EventTarget,
		const TOptional<FBattleEventSource>& SourceOverride,
		const TOptional<int64> Before,
		const TOptional<int64> After,
		const TOptional<int64> Delta,
		const TOptional<EBattleStat> AffectedStat = TOptional<EBattleStat>(),
		const TOptional<FConditionId> AffectedConditionId = TOptional<FConditionId>())
	{
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = Type;
		Event.Cause = Cause;
		Event.Outcome = Outcome;
		Event.SourceOverride = SourceOverride;
		Event.Targets.Add(EventTarget);
		Event.NumericBefore = Before;
		Event.NumericAfter = After;
		Event.NumericDelta = Delta;
		Event.AffectedStat = AffectedStat;
		Event.AffectedConditionId = AffectedConditionId;
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryConsumeStockpile(
		FBattleEffectExecutionResult& Result,
		const FBattleResolvedTarget& UserTarget)
	{
		FBattleBattlerState* User = UserTarget.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(UserTarget.GetBattler().BattlerId) : nullptr;
		if (User == nullptr)
		{
			return false;
		}
		FBattleConditionState* Stockpile =
			BattleEffectExecutorStockpilePrivate::FindMutableStockpile(*User);
		if (Stockpile == nullptr)
		{
			return true;
		}
		FBattleEventTarget EventTarget;
		if (!TryBuildEventTarget(UserTarget, EventTarget))
		{
			return false;
		}

		const FConditionId StockpileId = FBattleStockpileRules::GetConditionId();
		const FBattleStockpileCount Count = FBattleStockpileRules::Decode(Stockpile->LayerCount);
		User->Volatiles.RemoveAll(
			[StockpileId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == StockpileId;
			});

		const FBattleEventSource ConditionSource =
			BattleEffectExecutorStockpilePrivate::MakeConditionSource(
				*User, UserTarget.GetBattler().ActiveSlotId, StockpileId);
		BattleEffectExecutorStockpilePrivate::AppendEvent(
			Result,
			EBattleEventType::StatusChanged,
			EBattleEventCause::Rule,
			EBattleEffectExecutionOutcome::Applied,
			EventTarget,
			ConditionSource,
			Count.Layers,
			0,
			-Count.Layers,
			TOptional<EBattleStat>(),
			StockpileId);

		const TPair<EBattleStat, int32> Reverts[] = {
			{EBattleStat::Defense, Count.DefenseRaises},
			{EBattleStat::SpecialDefense, Count.SpecialDefenseRaises}};
		for (const auto& Revert : Reverts)
		{
			if (Revert.Value <= 0)
			{
				continue;
			}
			const FBattleStatStageChangeResult Change = User->Stages.ApplyChange(
				Revert.Key, -Revert.Value);
			if (Change.Outcome == EBattleStatStageChangeOutcome::Applied)
			{
				BattleEffectExecutorStockpilePrivate::AppendEvent(
					Result,
					EBattleEventType::StatStageChanged,
					EBattleEventCause::Rule,
					EBattleEffectExecutionOutcome::Applied,
					EventTarget,
					ConditionSource,
					Change.PreviousStage,
					Change.NewStage,
					Change.AppliedDelta,
					Revert.Key);
				if (Change.bClamped)
				{
					BattleEffectExecutorStockpilePrivate::AppendEvent(
						Result,
						EBattleEventType::EffectCapped,
						EBattleEventCause::Rule,
						EBattleEffectExecutionOutcome::Capped,
						EventTarget,
						ConditionSource,
						Change.PreviousStage,
						Change.NewStage,
						Change.AppliedDelta,
						Revert.Key);
				}
			}
			else if (Change.Outcome == EBattleStatStageChangeOutcome::Blocked)
			{
				BattleEffectExecutorStockpilePrivate::AppendEvent(
					Result,
					EBattleEventType::EffectCapped,
					EBattleEventCause::Rule,
					EBattleEffectExecutionOutcome::Capped,
					EventTarget,
					ConditionSource,
					Change.PreviousStage,
					Change.NewStage,
					0,
					Revert.Key);
			}
		}
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyStockpile(
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* User = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr
			|| !BattleEffectExecutorStockpilePrivate::IsLivingActiveBattler(User)
			|| !TryBuildEventTarget(Target, EventTarget))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleStockpileCount Count = FBattleStockpileRules::Read(*User);
		if (Count.Layers >= FBattleStockpileRules::MaximumLayers)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const FConditionId StockpileId = FBattleStockpileRules::GetConditionId();
		FBattleConditionState* Stockpile =
			BattleEffectExecutorStockpilePrivate::FindMutableStockpile(*User);
		if (Stockpile == nullptr)
		{
			Stockpile = &User->Volatiles.AddDefaulted_GetRef();
			Stockpile->ConditionId = StockpileId;
			Stockpile->CreationOrdinal = NextConditionCreationOrdinal++;
			Stockpile->SourceBattlerId = User->BattlerId;
		}
		const int32 OldLayers = Count.Layers;
		++Count.Layers;
		Stockpile->LayerCount = FBattleStockpileRules::Encode(Count);

		BattleEffectExecutorStockpilePrivate::AppendEvent(
			*ExecutionResult,
			EBattleEventType::StatusChanged,
			EBattleEventCause::Move,
			EBattleEffectExecutionOutcome::Applied,
			EventTarget,
			TOptional<FBattleEventSource>(),
			OldLayers,
			Count.Layers,
			1,
			TOptional<EBattleStat>(),
			StockpileId);

		const auto RaiseOne = [&](const EBattleStat Stat, int32& OutRemembered)
		{
			const FBattleStatStageChangeResult Change = User->Stages.ApplyChange(Stat, 1);
			if (Change.Outcome == EBattleStatStageChangeOutcome::Applied)
			{
				++OutRemembered;
				BattleEffectExecutorStockpilePrivate::AppendEvent(
					*ExecutionResult,
					EBattleEventType::StatStageChanged,
					EBattleEventCause::Move,
					EBattleEffectExecutionOutcome::Applied,
					EventTarget,
					TOptional<FBattleEventSource>(),
					Change.PreviousStage,
					Change.NewStage,
					Change.AppliedDelta,
					Stat);
			}
			else if (Change.Outcome == EBattleStatStageChangeOutcome::Blocked)
			{
				BattleEffectExecutorStockpilePrivate::AppendEvent(
					*ExecutionResult,
					EBattleEventType::EffectCapped,
					EBattleEventCause::Move,
					EBattleEffectExecutionOutcome::Capped,
					EventTarget,
					TOptional<FBattleEventSource>(),
					Change.PreviousStage,
					Change.NewStage,
					0,
					Stat);
			}
		};
		RaiseOne(EBattleStat::Defense, Count.DefenseRaises);
		RaiseOne(EBattleStat::SpecialDefense, Count.SpecialDefenseRaises);
		Stockpile->LayerCount = FBattleStockpileRules::Encode(Count);

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyStockpileHeal(
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* User = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr
			|| !BattleEffectExecutorStockpilePrivate::IsLivingActiveBattler(User)
			|| !TryBuildEventTarget(Target, EventTarget))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const FBattleStockpileCount Count = FBattleStockpileRules::Read(*User);
		if (Count.Layers <= 0)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		if (User->CurrentHP >= User->PermanentStats.MaxHP)
		{
			// Gen VII Swallow at full HP still consumes Stockpile (and reverts its Def/SpD).
			// Returning Applied with bPublishedOwnEvents keeps Outcome consistent with bStateMutated.
			BattleEffectExecutorStockpilePrivate::AppendEvent(
				*ExecutionResult,
				EBattleEventType::EffectFailed,
				EBattleEventCause::Move,
				EBattleEffectExecutionOutcome::Failed,
				EventTarget,
				TOptional<FBattleEventSource>(),
				TOptional<int64>(),
				TOptional<int64>(),
				TOptional<int64>());
			if (!TryConsumeStockpile(*ExecutionResult, Target))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		else
		{
			const int32 Heal = FBattleStockpileRules::GetSwallowHealAmount(
				Count.Layers, User->PermanentStats.MaxHP);
			const int32 OldHP = User->CurrentHP;
			User->CurrentHP = FMath::Min(User->PermanentStats.MaxHP, User->CurrentHP + Heal);
			const int32 AppliedDelta = User->CurrentHP - OldHP;
			BattleEffectExecutorStockpilePrivate::AppendEvent(
				*ExecutionResult,
				EBattleEventType::Healing,
				EBattleEventCause::Move,
				EBattleEffectExecutionOutcome::Applied,
				EventTarget,
				TOptional<FBattleEventSource>(),
				OldHP,
				User->CurrentHP,
				AppliedDelta);
			BattleEffectExecutorStockpilePrivate::AppendEvent(
				*ExecutionResult,
				EBattleEventType::HPChanged,
				EBattleEventCause::Move,
				EBattleEffectExecutionOutcome::Applied,
				EventTarget,
				TOptional<FBattleEventSource>(),
				OldHP,
				User->CurrentHP,
				AppliedDelta);
			if (!TryConsumeStockpile(*ExecutionResult, Target))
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

	bool FStateExecutionContext::TryApplyPostMoveStockpileConsume(
		FBattleEffectExecutionResult& Result,
		EBattleEffectExecutorError& OutError)
	{
		if (Request.Move == nullptr
			|| Request.Move->PowerRule != EBattleMovePowerRule::StockpileLayers)
		{
			return true;
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (!BattleEffectExecutorStockpilePrivate::IsLivingActiveBattler(User)
			|| FBattleStockpileRules::GetLayers(*User) <= 0)
		{
			return true;
		}
		FBattleBattlerTarget UserTarget;
		UserTarget.ActiveSlotId = Request.UserSlotId;
		UserTarget.BattlerId = Request.UserBattlerId;
		FBattleResolvedTarget ResolvedUser;
		if (!FBattleResolvedTarget::TryCreateBattler(UserTarget, ResolvedUser)
			|| !TryConsumeStockpile(Result, ResolvedUser))
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		return true;
	}
}

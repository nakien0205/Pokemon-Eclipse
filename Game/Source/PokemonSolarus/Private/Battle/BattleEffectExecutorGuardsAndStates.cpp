#include "BattleEffectExecutorContext.h"

#include "BattleGuardsAndStates.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

namespace BattleEffectExecutorGuardsAndStatesPrivate
{
	bool IsLivingBattler(const FBattleBattlerState* Battler)
	{
		return Battler != nullptr
			&& Battler->CurrentHP > 0
			&& !Battler->bFainted
			&& !Battler->bCaptured
			&& !Battler->bRemoved;
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::HasRemainingQueuedAction() const
	{
		if (State.LockedActions.IsEmpty())
		{
			return true;  // Direct executor tests run without a turn queue.
		}
		for (const FBattleLockedActionState& Action : State.LockedActions)
		{
			if (Action.ActionId == Request.ActionId || Action.bStarted || Action.bFinished)
			{
				continue;
			}
			const FBattlerId ActorId = Action.Decision.GetActingBattlerId();
			const FBattleBattlerState* Actor = FindBattler(ActorId);
			const FBattleActivePositionState* Active = FindActiveForBattler(ActorId);
			if (Active != nullptr
				&& Active->bAvailable
				&& BattleEffectExecutorGuardsAndStatesPrivate::IsLivingBattler(Actor))
			{
				return true;
			}
		}
		return false;
	}

	bool FStateExecutionContext::TryAdvanceStallChainOnly(FBattleBattlerState& User)
	{
		const FConditionId ProtectId = FBattleVolatileRules::GetProtectId();
		FBattleConditionState* Existing = FindMutableVolatile(User, ProtectId);
		if (Existing == nullptr)
		{
			FBattleTriggerSubject Source;
			if (!FBattleTriggerSubject::TryCreateBattler(User.BattlerId, Source)
				|| !TryRegisterVolatile(
					User,
					ProtectId,
					ProtectId.GetDefinitionId(),
					Source,
					TArray<FBattleTriggerSubject>(),
					TOptional<int32>(),
					FBattleVolatileRules::GetProtectInitialChainCounter(),
					false))
			{
				return false;
			}
			return TrySetVolatilePhaseSuppressed(
				User.BattlerId,
				ProtectId,
				EBattleTriggerPhase::BeforeHit,
				true);
		}

		const int32 NextCounter = FMath::Min(
			Existing->LayerCount * 3,
			FBattleVolatileRules::GetProtectMaximumChainCounter());
		if (!TrySetVolatileLayers(User.BattlerId, ProtectId, NextCounter)
			|| !TrySetVolatilePhaseSuppressed(
				User.BattlerId,
				ProtectId,
				EBattleTriggerPhase::BeforeHit,
				true)
			|| !TrySetVolatilePhaseSuppressed(
				User.BattlerId,
				ProtectId,
				EBattleTriggerPhase::EndTurn,
				false))
		{
			return false;
		}
		Existing->LayerCount = NextCounter;
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyEndure(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		const FConditionId EndureId = FBattleVolatileRules::GetEndureId();
		if (Effect.ConditionId != EndureId
			|| Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Target.GetBattler().BattlerId != Request.UserBattlerId)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Request.UserBattlerId);
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(EndureId);
		if (Battler == nullptr
			|| Definition == nullptr
			|| Definition->Kind != EBattleConditionKind::Volatile
			|| HasVolatile(*Battler, EndureId))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const FConditionId ProtectId = FBattleVolatileRules::GetProtectId();
		FBattleConditionState* ExistingProtect = FindMutableVolatile(*Battler, ProtectId);
		FBattleProtectAttemptFacts Facts;
		Facts.bHasQueuedAction = HasRemainingQueuedAction();
		Facts.bConsecutiveEligibleUse = ExistingProtect != nullptr;
		Facts.ChainCounter = ExistingProtect != nullptr ? ExistingProtect->LayerCount : 0;
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		RandomContext.RulePurpose = FBattleVolatileRules::GetProtectConsecutiveUsePurpose();
		FBattleProtectAttemptResult Attempt;
		if (!FBattleVolatileRules::TryResolveProtectAttempt(
				Facts,
				RandomContext,
				Random,
				Attempt))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (Attempt.bDrawConsumed && !TryAppendRandomDraw(Target, Attempt.Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		if (!Attempt.bSucceeded)
		{
			if (ExistingProtect != nullptr)
			{
				if (!TryCleanupVolatile(
						*Battler,
						ProtectId,
						EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				Battler->Volatiles.RemoveAll(
					[&ProtectId](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId == ProtectId;
					});
			}
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleTriggerSubject Source;
		if (!FBattleTriggerSubject::TryCreateBattler(Request.UserBattlerId, Source))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (ExistingProtect == nullptr)
		{
			if (!TryRegisterVolatile(
					*Battler,
					ProtectId,
					ProtectId.GetDefinitionId(),
					Source,
					TArray<FBattleTriggerSubject>(),
					TOptional<int32>(),
					Attempt.NextChainCounter,
					false)
				|| !TrySetVolatilePhaseSuppressed(
					Battler->BattlerId,
					ProtectId,
					EBattleTriggerPhase::BeforeHit,
					true))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		else
		{
			if (!TrySetVolatileLayers(Battler->BattlerId, ProtectId, Attempt.NextChainCounter)
				|| !TrySetVolatilePhaseSuppressed(
					Battler->BattlerId,
					ProtectId,
					EBattleTriggerPhase::BeforeHit,
					true)
				|| !TrySetVolatilePhaseSuppressed(
					Battler->BattlerId,
					ProtectId,
					EBattleTriggerPhase::EndTurn,
					false))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			ExistingProtect->LayerCount = Attempt.NextChainCounter;
		}

		if (!TryRegisterVolatile(
				*Battler,
				EndureId,
				EndureId.GetDefinitionId(),
				Source,
				TArray<FBattleTriggerSubject>(),
				TOptional<int32>(),
				1))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		return Result;
	}

	void FStateExecutionContext::TryApplyEndureFaintPrevention(
		const FBattleBattlerState& Battler,
		int32& InOutDamage) const
	{
		if (BattleGuardsAndStates::ShouldEndurePreventKnockout(
				BattleGuardsAndStates::HasEndure(Battler),
				bApplyingDirectMoveDamageHit,
				Battler.CurrentHP,
				InOutDamage))
		{
			InOutDamage = Battler.CurrentHP - 1;
		}
	}

	bool FStateExecutionContext::TryApplyHitVolatileReactions(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		const int64 ActualRemoved,
		const bool bAffectsSubstitute,
		const uint16 HitIndex)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Move.Category == EBattleMoveCategory::Status
			|| !DidHitReachHolder(ActualRemoved, bAffectsSubstitute))
		{
			return true;
		}
		FBattleBattlerState* Holder = FindMutableBattler(Target.GetBattler().BattlerId);
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		if (Holder == nullptr || User == nullptr || ExecutionResult == nullptr)
		{
			return false;
		}
		if (Holder->BattlerId == User->BattlerId)
		{
			return true;
		}

		const bool bHolderLiving = Holder->CurrentHP > 0 && !Holder->bFainted;
		const bool bUserLiving = User->CurrentHP > 0 && !User->bFainted;
		const bool bOpposing = Target.GetBattler().ActiveSlotId.GetSide()
			!= Request.UserSlotId.GetSide();

		auto BuildHolderSource = [&Holder, &Target](const FConditionId& ConditionId)
		{
			FBattleEventSource Source;
			Source.TrainerId = Holder->TrainerId;
			Source.BattlerId = Holder->BattlerId;
			Source.ActiveSlotId = Target.GetBattler().ActiveSlotId;
			Source.DefinitionId = ConditionId.GetDefinitionId();
			return Source;
		};

		if (bHolderLiving && BattleGuardsAndStates::HasRage(*Holder))
		{
			const FBattleStatStageChangeResult Change =
				Holder->Stages.ApplyChange(EBattleStat::Attack, 1);
			if (Change.Outcome == EBattleStatStageChangeOutcome::Invalid)
			{
				return false;
			}
			if (Change.Outcome == EBattleStatStageChangeOutcome::Applied)
			{
				FBattleEventTarget HolderTarget;
				if (!TryBuildEventTarget(Target, HolderTarget))
				{
					return false;
				}
				FBattleEffectExecutionEvent& Event =
					ExecutionResult->Events.AddDefaulted_GetRef();
				Event.Type = EBattleEventType::StatStageChanged;
				Event.Cause = EBattleEventCause::Rule;
				Event.Outcome = EBattleEffectExecutionOutcome::Applied;
				Event.SourceOverride = BuildHolderSource(BattleGuardsAndStates::GetRageId());
				Event.Targets.Add(MoveTemp(HolderTarget));
				Event.AffectedStat = EBattleStat::Attack;
				Event.NumericBefore = Change.PreviousStage;
				Event.NumericAfter = Change.NewStage;
				Event.NumericDelta = Change.AppliedDelta;
				Event.HitIndex = HitIndex;
				Event.HitCount = HitIndex;
			}
		}

		if (!bHolderLiving && bOpposing && bUserLiving
			&& BattleGuardsAndStates::HasDestinyBond(*Holder)
			&& !PendingDestinyBondSource.IsSet())
		{
			PendingDestinyBondSource = BuildHolderSource(BattleGuardsAndStates::GetDestinyBondId());
		}

		if (!bHolderLiving && bOpposing && bUserLiving
			&& BattleGuardsAndStates::HasGrudge(*Holder))
		{
			FBattleMoveSlotState* MoveSlot = User->Moves.FindByPredicate(
				[&Move](const FBattleMoveSlotState& Candidate)
				{
					return Candidate.MoveId == Move.Id;
				});
			if (MoveSlot != nullptr && MoveSlot->CurrentPP > 0)
			{
				FBattleResolvedTarget UserTarget;
				FBattleEventTarget UserEventTarget;
				if (!TryBuildUserTarget(UserTarget)
					|| !TryBuildEventTarget(UserTarget, UserEventTarget))
				{
					return false;
				}
				const int64 PreviousPP = MoveSlot->CurrentPP;
				MoveSlot->CurrentPP = 0;
				FBattleEffectExecutionEvent& Event =
					ExecutionResult->Events.AddDefaulted_GetRef();
				Event.Type = EBattleEventType::PPConsumed;
				Event.Cause = EBattleEventCause::Rule;
				Event.Outcome = EBattleEffectExecutionOutcome::Applied;
				Event.SourceOverride = BuildHolderSource(BattleGuardsAndStates::GetGrudgeId());
				Event.Targets.Add(MoveTemp(UserEventTarget));
				Event.NumericBefore = PreviousPP;
				Event.NumericAfter = 0;
				Event.NumericDelta = -PreviousPP;
			}
		}

		return true;
	}

	bool FStateExecutionContext::TryApplyPendingDestinyBond()
	{
		if (!PendingDestinyBondSource.IsSet())
		{
			return true;
		}
		const FBattleEventSource Source = PendingDestinyBondSource.GetValue();
		PendingDestinyBondSource.Reset();
		if (!IsSourceAbleToContinue())
		{
			return true;  // A later target's contact ability already knocked the user out.
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		FBattleResolvedTarget UserTarget;
		FBattleEventTarget UserEventTarget;
		if (User == nullptr
			|| ExecutionResult == nullptr
			|| !TryBuildUserTarget(UserTarget)
			|| !TryBuildEventTarget(UserTarget, UserEventTarget))
		{
			return false;
		}
		// Destiny Bond bypasses Magic Guard, Sturdy, Focus Sash, Endure, and Substitute.
		const int64 PreviousHP = User->CurrentHP;
		User->CurrentHP = 0;
		User->bFainted = true;
		User->bFaintTransitionPending = true;
		for (const EBattleEventType Type : {
			EBattleEventType::Damage,
			EBattleEventType::HPChanged})
		{
			FBattleEffectExecutionEvent& Event =
				ExecutionResult->Events.AddDefaulted_GetRef();
			Event.Type = Type;
			Event.Cause = EBattleEventCause::Rule;
			Event.Outcome = EBattleEffectExecutionOutcome::Applied;
			Event.SourceOverride = Source;
			Event.Targets.Add(UserEventTarget);
			Event.NumericBefore = PreviousHP;
			Event.NumericAfter = 0;
			Event.NumericDelta = -PreviousHP;
		}
		return true;
	}

	bool FStateExecutionContext::TryApplyPostMoveChargeConsume(
		FBattleEffectExecutionResult& Result,
		EBattleEffectExecutorError& OutError)
	{
		(void)Result;
		(void)OutError;
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		if (User != nullptr)
		{
			BattleGuardsAndStates::ClearPostMoveCharge(*User, Request.Move->Id);
		}
		return true;
	}

	bool FStateExecutionContext::TrySyncCopiedLaserFocus(
		const FBattleBattlerState& Target,
		FBattleBattlerState& User)
	{
		const FConditionId LaserFocusId = FBattleVolatileRules::GetLaserFocusId();
		if (HasVolatile(User, LaserFocusId))
		{
			if (!TryCleanupVolatile(User, LaserFocusId, EBattleTriggerCleanupReason::Removal))
			{
				return false;
			}
			User.Volatiles.RemoveAll(
				[&LaserFocusId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == LaserFocusId;
				});
		}
		if (!HasVolatile(Target, LaserFocusId))
		{
			return true;
		}
		FBattleTriggerSubject Source;
		return FBattleTriggerSubject::TryCreateBattler(User.BattlerId, Source)
			&& TryRegisterVolatile(
				User,
				LaserFocusId,
				LaserFocusId.GetDefinitionId(),
				Source,
				TArray<FBattleTriggerSubject>(),
				FBattleVolatileRules::GetLaserFocusDuration(),
				1);
	}
}

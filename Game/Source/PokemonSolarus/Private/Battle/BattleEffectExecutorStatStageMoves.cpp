#include "BattleEffectExecutorContext.h"

#include "Battle/BattleState.h"
#include "BattleEffectiveTypes.h"

namespace BattleEffectExecutorStatStageMovesPrivate
{
	FConditionId GetFocusEnergyConditionId()
	{
		FConditionId Id;
		const bool bValid = FConditionId::TryCreate(FName(TEXT("Condition.FocusEnergy")), Id);
		check(bValid);
		return Id;
	}

	int32 GetSlotOrder(const FActiveSlotId SlotId)
	{
		const int32 SideOffset = SlotId.GetSide() == EBattleSide::Player ? 0 : 2;
		const int32 PositionOffset = SlotId.GetPosition() == EBattlePosition::Left ? 0 : 1;
		return SideOffset + PositionOffset;
	}

	bool IsLivingActiveBattler(const FBattleBattlerState* Battler)
	{
		return Battler != nullptr
			&& Battler->CurrentHP > 0
			&& !Battler->bFainted
			&& !Battler->bCaptured
			&& !Battler->bRemoved;
	}

	bool HasVolatile(const FBattleBattlerState& Battler, const FConditionId& ConditionId)
	{
		return Battler.Volatiles.ContainsByPredicate(
			[&ConditionId](const FBattleConditionState& Existing)
			{
				return Existing.ConditionId == ConditionId;
			});
	}

	void CopyFocusEnergy(
		const FBattleBattlerState& Target,
		uint64& NextConditionCreationOrdinal,
		FBattleBattlerState& User)
	{
		// Focus Energy is copied alongside Laser Focus (synced via TrySyncCopiedLaserFocus).
		const FConditionId FocusEnergyId = GetFocusEnergyConditionId();
		if (!HasVolatile(Target, FocusEnergyId))
		{
			User.Volatiles.RemoveAll(
				[&FocusEnergyId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == FocusEnergyId;
				});
		}
		else if (!HasVolatile(User, FocusEnergyId))
		{
			FBattleConditionState& Added = User.Volatiles.AddDefaulted_GetRef();
			Added.ConditionId = FocusEnergyId;
			Added.CreationOrdinal = NextConditionCreationOrdinal++;
			Added.SourceBattlerId = User.BattlerId;
		}
	}

	void SwapOneStat(
		FBattleBattlerState& User,
		FBattleBattlerState& Target,
		const EBattleStat Stat)
	{
		int32 UserStage = 0;
		int32 TargetStage = 0;
		if (User.Stages.TryGetStage(Stat, UserStage)
			&& Target.Stages.TryGetStage(Stat, TargetStage))
		{
			User.Stages.ApplyChange(Stat, TargetStage - UserStage);
			Target.Stages.ApplyChange(Stat, UserStage - TargetStage);
		}
	}

	void AppendMoveEvent(
		FBattleEffectExecutionResult& Result,
		const EBattleEventType Type,
		const EBattleEffectExecutionOutcome Outcome,
		const FBattleEventTarget& EventTarget,
		const TOptional<int64> Before,
		const TOptional<int64> After,
		const TOptional<int64> Delta,
		const TOptional<EBattleStat> AffectedStat = TOptional<EBattleStat>())
	{
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = Type;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = Outcome;
		Event.Targets.Add(EventTarget);
		Event.NumericBefore = Before;
		Event.NumericAfter = After;
		Event.NumericDelta = Delta;
		Event.AffectedStat = AffectedStat;
	}
}

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::ApplyCopyStatStages(
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleBattlerState* Other = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindBattler(Target.GetBattler().BattlerId) : nullptr;
		if (!BattleEffectExecutorStatStageMovesPrivate::IsLivingActiveBattler(User)
			|| !BattleEffectExecutorStatStageMovesPrivate::IsLivingActiveBattler(Other))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		for (uint8 Index = 0; Index <= static_cast<uint8>(EBattleStat::Evasion); ++Index)
		{
			const EBattleStat Stat = static_cast<EBattleStat>(Index);
			int32 UserStage = 0;
			int32 TargetStage = 0;
			if (User->Stages.TryGetStage(Stat, UserStage)
				&& Other->Stages.TryGetStage(Stat, TargetStage))
			{
				User->Stages.ApplyChange(Stat, TargetStage - UserStage);
			}
		}
		BattleEffectExecutorStatStageMovesPrivate::CopyFocusEnergy(
			*Other, NextConditionCreationOrdinal, *User);
		if (!TrySyncCopiedLaserFocus(*Other, *User))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplySwapStatStages(
		const FBattleResolvedTarget& Target,
		const EBattleStat StatA,
		const EBattleStat StatB)
	{
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		FBattleBattlerState* Other = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		if (!BattleEffectExecutorStatStageMovesPrivate::IsLivingActiveBattler(User)
			|| !BattleEffectExecutorStatStageMovesPrivate::IsLivingActiveBattler(Other))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		BattleEffectExecutorStatStageMovesPrivate::SwapOneStat(*User, *Other, StatA);
		BattleEffectExecutorStatStageMovesPrivate::SwapOneStat(*User, *Other, StatB);

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplySetStatStageWithHPCost(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* User = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr
			|| !BattleEffectExecutorStatStageMovesPrivate::IsLivingActiveBattler(User)
			|| !TryBuildEventTarget(Target, EventTarget)
			|| Effect.MagnitudeNumerator <= 0
			|| Effect.MagnitudeDenominator <= 0)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const int32 Cost = static_cast<int32>(
			static_cast<int64>(User->PermanentStats.MaxHP)
			* Effect.MagnitudeNumerator / Effect.MagnitudeDenominator);
		int32 CurrentStage = 0;
		if (Cost <= 0
			|| User->CurrentHP <= Cost
			|| !User->Stages.TryGetStage(Effect.Stat, CurrentStage)
			|| CurrentStage >= FBattleStatStages::MaximumStage)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const int32 OldHP = User->CurrentHP;
		User->CurrentHP -= Cost;
		BattleEffectExecutorStatStageMovesPrivate::AppendMoveEvent(
			*ExecutionResult,
			EBattleEventType::HPChanged,
			EBattleEffectExecutionOutcome::Applied,
			EventTarget,
			OldHP,
			User->CurrentHP,
			-Cost);

		// Pass the exact delta to +6 so ApplyChange does not report a spurious clamp.
		const int32 ExactDelta = FBattleStatStages::MaximumStage - CurrentStage;
		const FBattleStatStageChangeResult Change = User->Stages.ApplyChange(
			Effect.Stat, ExactDelta);
		BattleEffectExecutorStatStageMovesPrivate::AppendMoveEvent(
			*ExecutionResult,
			EBattleEventType::StatStageChanged,
			EBattleEffectExecutionOutcome::Applied,
			EventTarget,
			Change.PreviousStage,
			Change.NewStage,
			Change.AppliedDelta,
			Effect.Stat);

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyModifyRandomStatStage(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* User = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr
			|| !BattleEffectExecutorStatStageMovesPrivate::IsLivingActiveBattler(User)
			|| !TryBuildEventTarget(Target, EventTarget))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		TArray<EBattleStat> Candidates;
		for (uint8 Index = 0; Index <= static_cast<uint8>(EBattleStat::Evasion); ++Index)
		{
			const EBattleStat Stat = static_cast<EBattleStat>(Index);
			int32 Stage = 0;
			if (User->Stages.TryGetStage(Stat, Stage)
				&& Stage < FBattleStatStages::MaximumStage)
			{
				Candidates.Add(Stat);
			}
		}
		if (Candidates.IsEmpty())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		if (!FDefinitionId::TryCreate(
				FName(TEXT("Rule.Move.RandomStatStage")), RandomContext.RulePurpose))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleRandomDraw Draw;
		if (!Random.TryDrawUniform(0, Candidates.Num() - 1, RandomContext, Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!TryAppendRandomDraw(Target, Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const EBattleStat ChosenStat = Candidates[Draw.Result];
		const FBattleStatStageChangeResult Change = User->Stages.ApplyChange(
			ChosenStat, Effect.MagnitudeNumerator);
		BattleEffectExecutorStatStageMovesPrivate::AppendMoveEvent(
			*ExecutionResult,
			EBattleEventType::StatStageChanged,
			EBattleEffectExecutionOutcome::Applied,
			EventTarget,
			Change.PreviousStage,
			Change.NewStage,
			Change.AppliedDelta,
			ChosenStat);
		if (Change.bClamped)
		{
			BattleEffectExecutorStatStageMovesPrivate::AppendMoveEvent(
				*ExecutionResult,
				EBattleEventType::EffectCapped,
				EBattleEffectExecutionOutcome::Capped,
				EventTarget,
				Change.PreviousStage,
				Change.NewStage,
				Change.AppliedDelta,
				ChosenStat);
		}

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyBoostGroundedGrassTypes(
		const FBattleMoveEffectDescriptor& Effect)
	{
		if (ExecutionResult == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		TArray<FActiveSlotId> OrderedSlots;
		for (const FBattleActivePositionState& Position : ActivePositions)
		{
			if (Position.bAvailable && Position.BattlerId.IsValid())
			{
				OrderedSlots.Add(Position.ActiveSlotId);
			}
		}
		OrderedSlots.Sort(
			[](const FActiveSlotId Left, const FActiveSlotId Right)
			{
				return BattleEffectExecutorStatStageMovesPrivate::GetSlotOrder(Left)
					< BattleEffectExecutorStatStageMovesPrivate::GetSlotOrder(Right);
			});

		struct FEligibleTarget
		{
			FBattlerId BattlerId;
			FActiveSlotId SlotId;
		};
		TArray<FEligibleTarget> EligibleTargets;
		for (const FActiveSlotId SlotId : OrderedSlots)
		{
			const FBattleActivePositionState* Position = ActivePositions.FindByPredicate(
				[SlotId](const FBattleActivePositionState& Entry)
				{
					return Entry.ActiveSlotId == SlotId;
				});
			const FBattleBattlerState* Battler = Position != nullptr
				? FindBattler(Position->BattlerId) : nullptr;
			if (!BattleEffectExecutorStatStageMovesPrivate::IsLivingActiveBattler(Battler))
			{
				continue;
			}
			const FBattleSpeciesFormDefinition* Species =
				State.Catalog.FindSpeciesForm(Battler->SpeciesFormId);
			if (Species == nullptr
				|| !FBattleEffectiveTypes::Resolve(*Species, *Battler).Has(EPokemonType::Grass))
			{
				continue;
			}
			bool bGrounded = false;
			if (!TryIsGrounded(*Battler, bGrounded, false))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (bGrounded)
			{
				EligibleTargets.Add({Battler->BattlerId, SlotId});
			}
		}

		if (EligibleTargets.IsEmpty())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		constexpr EBattleStat BoostedStats[] = {EBattleStat::Attack, EBattleStat::SpecialAttack};
		for (const FEligibleTarget& Entry : EligibleTargets)
		{
			FBattleBattlerState* Battler = FindMutableBattler(Entry.BattlerId);
			FBattleBattlerTarget BattlerTarget;
			BattlerTarget.BattlerId = Entry.BattlerId;
			BattlerTarget.ActiveSlotId = Entry.SlotId;
			FBattleResolvedTarget ResolvedTarget;
			FBattleEventTarget EventTarget;
			if (Battler == nullptr
				|| !FBattleResolvedTarget::TryCreateBattler(BattlerTarget, ResolvedTarget)
				|| !TryBuildEventTarget(ResolvedTarget, EventTarget))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}

			for (const EBattleStat Stat : BoostedStats)
			{
				const FBattleStatStageChangeResult Change = Battler->Stages.ApplyChange(
					Stat, Effect.MagnitudeNumerator);
				if (Change.Outcome == EBattleStatStageChangeOutcome::Applied)
				{
					BattleEffectExecutorStatStageMovesPrivate::AppendMoveEvent(
						*ExecutionResult,
						EBattleEventType::StatStageChanged,
						EBattleEffectExecutionOutcome::Applied,
						EventTarget,
						Change.PreviousStage,
						Change.NewStage,
						Change.AppliedDelta,
						Stat);
					if (Change.bClamped)
					{
						BattleEffectExecutorStatStageMovesPrivate::AppendMoveEvent(
							*ExecutionResult,
							EBattleEventType::EffectCapped,
							EBattleEffectExecutionOutcome::Capped,
							EventTarget,
							Change.PreviousStage,
							Change.NewStage,
							Change.AppliedDelta,
							Stat);
					}
				}
				else if (Change.Outcome == EBattleStatStageChangeOutcome::Blocked)
				{
					BattleEffectExecutorStatStageMovesPrivate::AppendMoveEvent(
						*ExecutionResult,
						EBattleEventType::EffectCapped,
						EBattleEffectExecutionOutcome::Capped,
						EventTarget,
						Change.PreviousStage,
						Change.NewStage,
						0,
						Stat);
				}
			}
		}

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}
}

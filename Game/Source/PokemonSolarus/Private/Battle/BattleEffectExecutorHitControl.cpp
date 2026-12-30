#include "BattleEffectExecutorContext.h"

#include "BattleForcedGrounding.h"
#include "BattleHitControl.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::CheckVolatileImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Move.Type != EPokemonType::Ground
			|| EnumHasAllFlags(Move.Flags, EBattleMoveFlags::TypelessDamage)
			|| (Move.Category == EBattleMoveCategory::Status
				&& !EnumHasAllFlags(Move.Flags, EBattleMoveFlags::RespectsTypeImmunity)))
		{
			return Applied();
		}
		const FBattleBattlerState* Defender = FindBattler(Target.GetBattler().BattlerId);
		if (Defender == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (BattleHitControl::HasAirborneVolatile(*Defender)
			&& !BattleForcedGrounding::IsForcedToGround(*Defender, Field))
		{
			return Outcome(EBattleEffectExecutionOutcome::Immune);
		}
		return Applied();
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyLockOnTarget(
		const FBattleResolvedTarget& Target)
	{
		if (ExecutionResult == nullptr
			|| Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleBattlerState* TargetBattler = FindBattler(Target.GetBattler().BattlerId);
		const FConditionId LockOnId = FBattleVolatileRules::GetLockOnId();
		const FBattleConditionDefinition* Definition = State.Catalog.FindCondition(LockOnId);
		if (User == nullptr
			|| TargetBattler == nullptr
			|| Definition == nullptr
			|| Definition->Kind != EBattleConditionKind::Volatile
			|| HasVolatile(*User, LockOnId))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleTriggerSubject Source;
		TArray<FBattleTriggerSubject> Targets;
		if (!FBattleTriggerSubject::TryCreateBattler(TargetBattler->BattlerId, Source)
			|| !TryRegisterVolatile(
				*User,
				LockOnId,
				LockOnId.GetDefinitionId(),
				Source,
				Targets,
				FBattleVolatileRules::GetLockOnDuration(),
				1))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleEventTarget UserEventTarget;
		UserEventTarget.TrainerId = User->TrainerId;
		UserEventTarget.BattlerId = User->BattlerId;
		UserEventTarget.ActiveSlotId = Request.UserSlotId;

		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::StatusChanged;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(MoveTemp(UserEventTarget));
		Event.NumericBefore = 0;
		Event.NumericAfter = 1;
		Event.NumericDelta = 1;
		Event.AffectedConditionId = LockOnId;

		FBattleEffectHookResult Result = Applied();
		Result.NumericBefore = 0;
		Result.NumericAfter = 1;
		Result.NumericDelta = 1;
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	bool FStateExecutionContext::TryRemoveAirborneVolatiles(
		FBattleBattlerState& Battler,
		const EBattleEventCause Cause)
	{
		const FConditionId AirborneIds[] = {
			FBattleVolatileRules::GetMagnetRiseId(),
			FBattleVolatileRules::GetTelekinesisId()
		};
		for (const FConditionId& Id : AirborneIds)
		{
			if (!HasVolatile(Battler, Id))
			{
				continue;
			}
			if (!TryCleanupVolatile(Battler, Id, EBattleTriggerCleanupReason::Removal))
			{
				return false;
			}
			Battler.Volatiles.RemoveAll([&Id](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == Id;
			});
			if (ExecutionResult != nullptr)
			{
				const FBattleActivePositionState* Active = FindActiveForBattler(Battler.BattlerId);
				if (Active != nullptr && Active->bAvailable)
				{
					FBattleEventTarget EventTarget;
					EventTarget.TrainerId = Battler.TrainerId;
					EventTarget.BattlerId = Battler.BattlerId;
					EventTarget.ActiveSlotId = Active->ActiveSlotId;

					FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
					Event.Type = EBattleEventType::StatusChanged;
					Event.Cause = Cause;
					Event.Outcome = EBattleEffectExecutionOutcome::Applied;
					Event.Targets.Add(MoveTemp(EventTarget));
					Event.NumericBefore = 1;
					Event.NumericAfter = 0;
					Event.NumericDelta = -1;
					Event.AffectedConditionId = Id;
				}
			}
		}
		return true;
	}

	bool FStateExecutionContext::TryApplyGravityStart(const FBattleResolvedTarget& FieldTarget)
	{
		if (ExecutionResult == nullptr)
		{
			return false;
		}
		FBattleEventTarget EventTarget;
		if (!TryBuildEventTarget(FieldTarget, EventTarget))
		{
			return false;
		}
		// FieldEffectChanged events omit AffectedConditionId (matching BattleEffectExecutor.cpp).
		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::FieldEffectChanged;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(MoveTemp(EventTarget));
		Event.NumericBefore = 0;
		Event.NumericAfter = 1;
		Event.NumericDelta = 1;

		for (const FBattleActivePositionState& Position : ActivePositions)
		{
			if (!Position.bAvailable || !Position.BattlerId.IsValid())
			{
				continue;
			}
			FBattleBattlerState* Battler = FindMutableBattler(Position.BattlerId);
			if (Battler == nullptr
				|| Battler->CurrentHP <= 0
				|| Battler->bFainted
				|| Battler->bCaptured
				|| Battler->bRemoved)
			{
				continue;
			}
			if (HasVolatile(*Battler, FBattleVolatileRules::GetFlySemiInvulnerableId())
				&& !TryLandTarget(*Battler))
			{
				return false;
			}
			if (!TryRemoveAirborneVolatiles(*Battler, EBattleEventCause::Rule))
			{
				return false;
			}
		}
		return true;
	}
}

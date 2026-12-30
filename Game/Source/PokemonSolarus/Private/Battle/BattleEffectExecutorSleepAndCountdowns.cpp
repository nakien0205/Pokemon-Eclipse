#include "BattleEffectExecutorUserStatusEvent.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"
#include "Battle/BattleTargeting.h"
#include "Battle/BattleVolatile.h"
#include "BattleEffectiveTypes.h"
#include "BattleSleepAndCountdowns.h"

namespace BattleEffectExecutorSleepAndCountdownsPrivate
{
	int32 GetSlotOrder(const FActiveSlotId SlotId)
	{
		return (SlotId.GetSide() == EBattleSide::Player ? 0 : 2)
			+ (SlotId.GetPosition() == EBattlePosition::Left ? 0 : 1);
	}

	bool IsLivingActive(const FBattleBattlerState* Battler)
	{
		return Battler != nullptr
			&& Battler->CurrentHP > 0
			&& !Battler->bFainted
			&& !Battler->bCaptured
			&& !Battler->bRemoved;
	}

	void AppendMoveEvent(
		FBattleEffectExecutionResult& Result,
		const EBattleEventType Type,
		const EBattleEventCause Cause,
		const EBattleEffectExecutionOutcome Outcome,
		const FBattleEventTarget& Target,
		const TOptional<int64>& Before = TOptional<int64>(),
		const TOptional<int64>& After = TOptional<int64>(),
		const TOptional<int64>& Delta = TOptional<int64>(),
		const TOptional<EBattleStat>& Stat = TOptional<EBattleStat>(),
		const TOptional<FConditionId>& ConditionId = TOptional<FConditionId>(),
		const TOptional<FBattleEventSource>& SourceOverride = TOptional<FBattleEventSource>())
	{
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = Type;
		Event.Cause = Cause;
		Event.Outcome = Outcome;
		Event.Targets.Add(Target);
		Event.NumericBefore = Before;
		Event.NumericAfter = After;
		Event.NumericDelta = Delta;
		Event.AffectedStat = Stat;
		Event.AffectedConditionId = ConditionId;
		Event.SourceOverride = SourceOverride;
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryClearNightmareVolatile(FBattleBattlerState& Battler)
	{
		const FConditionId NightmareId = FBattleVolatileRules::GetNightmareId();
		if (!HasVolatile(Battler, NightmareId))
		{
			return true;
		}
		if (!TryCleanupVolatile(Battler, NightmareId, EBattleTriggerCleanupReason::Removal))
		{
			return false;
		}
		Battler.Volatiles.RemoveAll(
			[&NightmareId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == NightmareId;
			});
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyCurse(const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorSleepAndCountdownsPrivate;
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleSpeciesFormDefinition* UserSpecies = User != nullptr
			? State.Catalog.FindSpeciesForm(User->SpeciesFormId) : nullptr;
		if (ExecutionResult == nullptr || !IsLivingActive(User) || UserSpecies == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const FBattleEffectiveTypes UserTypes = FBattleEffectiveTypes::Resolve(*UserSpecies, *User);
		if (!BattleSleepAndCountdowns::HasGhostType(UserTypes))
		{
			FBattleResolvedTarget UserTarget;
			FBattleEventTarget UserEventTarget;
			if (!TryBuildUserTarget(UserTarget) || !TryBuildEventTarget(UserTarget, UserEventTarget))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			const TPair<EBattleStat, int32> Changes[] = {
				{EBattleStat::Speed, -1},
				{EBattleStat::Attack, 1},
				{EBattleStat::Defense, 1}
			};
			bool bAnyMutated = false;
			for (const TPair<EBattleStat, int32>& Pair : Changes)
			{
				const FBattleStatStageChangeResult Change =
					User->Stages.ApplyChange(Pair.Key, Pair.Value);
				if (Change.Outcome == EBattleStatStageChangeOutcome::Applied)
				{
					AppendMoveEvent(
						*ExecutionResult,
						EBattleEventType::StatStageChanged,
						EBattleEventCause::Move,
						EBattleEffectExecutionOutcome::Applied,
						UserEventTarget,
						Change.PreviousStage,
						Change.NewStage,
						Change.AppliedDelta,
						Pair.Key);
					bAnyMutated = true;
				}
				else
				{
					AppendMoveEvent(
						*ExecutionResult,
						EBattleEventType::EffectCapped,
						EBattleEventCause::Move,
						EBattleEffectExecutionOutcome::Capped,
						UserEventTarget,
						Change.PreviousStage,
						Change.NewStage,
						0,
						Pair.Key);
				}
			}
			FBattleEffectHookResult Result = bAnyMutated
				? Applied()
				: Outcome(EBattleEffectExecutionOutcome::Capped);
			Result.bStateMutated = bAnyMutated;
			Result.bPublishedOwnEvents = true;
			return Result;
		}

		FBattleBattlerState* Other = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindMutableBattler(Target.GetBattler().BattlerId) : nullptr;
		FBattleResolvedTarget UserTarget;
		FBattleEventTarget UserEventTarget;
		FBattleEventTarget OtherEventTarget;
		if (!IsLivingActive(Other)
			|| Other->BattlerId == User->BattlerId
			|| !TryBuildUserTarget(UserTarget)
			|| !TryBuildEventTarget(UserTarget, UserEventTarget)
			|| !TryBuildEventTarget(Target, OtherEventTarget))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		const FConditionId CurseId = FBattleVolatileRules::GetCurseId();
		if (HasVolatile(*Other, CurseId))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		// Pay half max HP as an HP cost (no Damage event, bypasses Magic Guard, can faint user).
		const int32 Cost = BattleSleepAndCountdowns::GetGhostCurseHPCost(User->PermanentStats.MaxHP);
		const int32 OldHP = User->CurrentHP;
		const int32 AppliedCost = FMath::Min(OldHP, Cost);
		User->CurrentHP -= AppliedCost;
		if (User->CurrentHP == 0)
		{
			User->bFainted = true;
			User->bFaintTransitionPending = true;
		}
		AppendMoveEvent(
			*ExecutionResult,
			EBattleEventType::HPChanged,
			EBattleEventCause::Move,
			EBattleEffectExecutionOutcome::Applied,
			UserEventTarget,
			OldHP,
			User->CurrentHP,
			-AppliedCost);

		FBattleTriggerSubject Source;
		TArray<FBattleTriggerSubject> Targets;
		if (!FBattleTriggerSubject::TryCreateBattler(User->BattlerId, Source)
			|| !TryRegisterVolatile(
				*Other,
				CurseId,
				CurseId.GetDefinitionId(),
				Source,
				Targets,
				TOptional<int32>(),
				1))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		AppendMoveEvent(
			*ExecutionResult,
			EBattleEventType::StatusChanged,
			EBattleEventCause::Move,
			EBattleEffectExecutionOutcome::Applied,
			OtherEventTarget,
			0,
			1,
			1,
			TOptional<EBattleStat>(),
			CurseId);
		// The executor updates only the cursed target; the user paid HP and may eat a Berry.
		RunImmediateUpdate(UserTarget);
		if (!IsRuntimeValid())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyPerishSong(
		const FBattleResolvedTarget& FieldTarget)
	{
		using namespace BattleEffectExecutorSleepAndCountdownsPrivate;
		(void)FieldTarget;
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
				return GetSlotOrder(Left) < GetSlotOrder(Right);
			});

		const FConditionId PerishSongId = FBattleVolatileRules::GetPerishSongId();
		FBattleTriggerSubject Source;
		if (!FBattleTriggerSubject::TryCreateBattler(Request.UserBattlerId, Source))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}

		bool bAnyEffectOrImmunity = false;
		bool bAnyApplied = false;
		for (const FActiveSlotId SlotId : OrderedSlots)
		{
			const FBattleActivePositionState* Position = ActivePositions.FindByPredicate(
				[SlotId](const FBattleActivePositionState& Entry)
				{
					return Entry.ActiveSlotId == SlotId;
				});
			FBattleBattlerState* Battler = Position != nullptr
				? FindMutableBattler(Position->BattlerId) : nullptr;
			if (!IsLivingActive(Battler))
			{
				continue;
			}
			FBattleEventTarget EventTarget;
			EventTarget.TrainerId = Battler->TrainerId;
			EventTarget.BattlerId = Battler->BattlerId;
			EventTarget.ActiveSlotId = SlotId;

			// Gen VII: Soundproof blocks Perish Song, including the user's own use.
			if (FBattleAbilityRules::GetKind(Battler->AbilityId) == EBattleAbilityKind::Soundproof)
			{
				bool bIgnored = false;
				if (Battler->BattlerId != Request.UserBattlerId
					&& !TryIsAbilityHookIgnoredForMove(
						*Battler,
						EBattleTriggerPhase::BeforeHit,
						EBattleAbilityItemHookPoint::TypeImmunity,
						bIgnored))
				{
					SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				if (FBattleAbilityRules::ShouldSoundproofBlockMove(
						Battler->AbilityId,
						Battler->bAbilitySuppressed,
						bIgnored,
						true))
				{
					FBattleAbilityItemEffectRequest AbilityRequest;
					FBattleEventSource AbilitySource;
					if (!TryGetAbilityEffectRequest(
							*Battler,
							EBattleTriggerPhase::BeforeHit,
							EBattleAbilityItemHookPoint::TypeImmunity,
							AbilityRequest)
						|| !TryRecordAbilityActivation(
							AbilityRequest,
							EBattleAbilityItemActivationOutcome::Applied,
							*Battler)
						|| !TryBuildAbilityEventSource(*Battler, AbilitySource))
					{
						SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
						return Outcome(EBattleEffectExecutionOutcome::Failed);
					}
					AppendMoveEvent(
						*ExecutionResult,
						EBattleEventType::Immunity,
						EBattleEventCause::Rule,
						EBattleEffectExecutionOutcome::Immune,
						EventTarget,
						TOptional<int64>(),
						TOptional<int64>(),
						TOptional<int64>(),
						TOptional<EBattleStat>(),
						TOptional<FConditionId>(),
						AbilitySource);
					bAnyEffectOrImmunity = true;
					continue;
				}
			}

			if (HasVolatile(*Battler, PerishSongId))
			{
				continue;
			}
			TArray<FBattleTriggerSubject> Targets;
			if (!TryRegisterVolatile(
					*Battler,
					PerishSongId,
					PerishSongId.GetDefinitionId(),
					Source,
					Targets,
					FBattleVolatileRules::GetPerishSongDuration(),
					1))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			AppendMoveEvent(
				*ExecutionResult,
				EBattleEventType::StatusChanged,
				EBattleEventCause::Move,
				EBattleEffectExecutionOutcome::Applied,
				EventTarget,
				0,
				1,
				1,
				TOptional<EBattleStat>(),
				PerishSongId);
			bAnyApplied = true;
			bAnyEffectOrImmunity = true;
		}

		if (!bAnyEffectOrImmunity)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = bAnyApplied;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	bool FStateExecutionContext::TryWakeAllSleepingActiveBattlers()
	{
		using namespace BattleEffectExecutorSleepAndCountdownsPrivate;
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
				return GetSlotOrder(Left) < GetSlotOrder(Right);
			});

		const FConditionId SleepId = FBattleMajorStatusRules::GetSleepId();
		for (const FActiveSlotId SlotId : OrderedSlots)
		{
			const FBattleActivePositionState* Position = ActivePositions.FindByPredicate(
				[SlotId](const FBattleActivePositionState& Entry)
				{
					return Entry.ActiveSlotId == SlotId;
				});
			FBattleBattlerState* Battler = Position != nullptr
				? FindMutableBattler(Position->BattlerId) : nullptr;
			if (!IsLivingActive(Battler) || Battler->MajorStatusId != SleepId)
			{
				continue;
			}
			if (!TryCureMajorStatusByMove(*Battler))
			{
				return false;
			}
		}
		return true;
	}

	bool FStateExecutionContext::TryApplyPostMoveUproar(
		FBattleEffectExecutionResult& Result,
		EBattleEffectExecutorError& OutError)
	{
		using namespace BattleEffectExecutorSleepAndCountdownsPrivate;
		if (!BattleSleepAndCountdowns::IsUproarMove(*Request.Move))
		{
			return true;
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		FBattleResolvedTarget ResolvedUser;
		if (User == nullptr || !TryBuildUserTarget(ResolvedUser))
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}
		if (!IsLivingActive(User))
		{
			return true;
		}

		const FConditionId UproarId = FBattleVolatileRules::GetUproarId();
		const bool bConnected = bMoveAffectedDifferentBattler;
		FBattleConditionState* Lock = FindMutableVolatile(*User, UproarId);
		if (!bConnected)
		{
			if (Lock != nullptr)
			{
				if (!TryCleanupVolatile(*User, UproarId, EBattleTriggerCleanupReason::Removal))
				{
					OutError = EBattleEffectExecutorError::InvalidHookResult;
					return false;
				}
				User->Volatiles.RemoveAll(
					[&UproarId](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId == UproarId;
					});
				if (!TryAppendUserStatusEvent(*this, Result, ResolvedUser, UproarId, 1, 0))
				{
					OutError = EBattleEffectExecutorError::InvalidHookResult;
					return false;
				}
			}
			return true;
		}

		if (Lock == nullptr)
		{
			FBattleTriggerSubject Source;
			TArray<FBattleTriggerSubject> Targets;
			if (!FBattleTriggerSubject::TryCreateBattler(User->BattlerId, Source)
				|| !TryRegisterVolatile(
					*User,
					UproarId,
					UproarId.GetDefinitionId(),
					Source,
					Targets,
					FBattleVolatileRules::GetUproarDuration(),
					1)
				|| !TryAppendUserStatusEvent(*this, Result, ResolvedUser, UproarId, 0, 1))
			{
				OutError = EBattleEffectExecutorError::InvalidHookResult;
				return false;
			}
		}
		else
		{
			Lock->LayerCount = 1; // Resolved this turn.
		}

		if (!TryWakeAllSleepingActiveBattlers())
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		return true;
	}
}

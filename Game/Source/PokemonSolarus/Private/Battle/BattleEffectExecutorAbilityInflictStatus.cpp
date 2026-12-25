#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"

// The one path an ability uses to give another battler a major status: Static, Poison Point,
// Effect Spore, Flame Body, Poison Touch, and Synchronize.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryBuildAbilityEventSource(
		const FBattleBattlerState& Holder,
		FBattleEventSource& OutSource) const
	{
		const FBattleActivePositionState* Active = FindActiveForBattler(Holder.BattlerId);
		if (Active == nullptr)
		{
			return false;
		}
		OutSource = FBattleEventSource();
		OutSource.TrainerId = Holder.TrainerId;
		OutSource.BattlerId = Holder.BattlerId;
		OutSource.ActiveSlotId = Active->ActiveSlotId;
		OutSource.DefinitionId = Holder.AbilityId.GetDefinitionId();
		return true;
	}

	bool FStateExecutionContext::TryInflictStatusByAbility(
		const FBattleBattlerState& Holder,
		const FBattleResolvedTarget& Victim,
		const FConditionId& StatusId,
		const EBattleTriggerPhase Phase,
		const EBattleAbilityItemHookPoint HookPoint,
		const TOptional<uint16>& HitIndex)
	{
		const FBattleBattlerState* VictimState =
			FindBattler(Victim.GetBattler().BattlerId);
		FBattleEventSource Source;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr || VictimState == nullptr
			|| !TryBuildAbilityEventSource(Holder, Source)
			|| !TryBuildEventTarget(Victim, EventTarget))
		{
			return false;
		}
		auto AddEvent = [this, &EventTarget, &HitIndex](
			const EBattleEventType Type,
			const EBattleEffectExecutionOutcome Outcome,
			const FBattleEventSource& EventSource) -> FBattleEffectExecutionEvent&
		{
			FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
			Event.Type = Type;
			Event.Cause = EBattleEventCause::Rule;
			Event.Outcome = Outcome;
			Event.SourceOverride = EventSource;
			Event.Targets.Add(EventTarget);
			if (HitIndex.IsSet())
			{
				Event.HitIndex = HitIndex;
				Event.HitCount = static_cast<uint16>(1);
			}
			return Event;
		};

		EBattleEffectExecutionOutcome Eligibility = EBattleEffectExecutionOutcome::Invalid;
		if (!TryEvaluateMajorStatusEligibility(
				StatusId, Victim, Source.ActiveSlotId.GetSide(), false, false, Eligibility))
		{
			return false;
		}
		if (Eligibility != EBattleEffectExecutionOutcome::Applied)
		{
			return true;
		}

		FBattleMoveEffectDescriptor StatusEffect;
		StatusEffect.Kind = EBattleMoveEffectKind::ApplyCondition;
		StatusEffect.ConditionId = StatusId;
		bool bPreventedByAbility = false;
		if (!TryPreventStatusAbilityEffect(StatusEffect, Victim, true, bPreventedByAbility))
		{
			return false;
		}
		if (bPreventedByAbility)
		{
			FBattleEventSource VictimSource;
			if (!TryBuildAbilityEventSource(*VictimState, VictimSource))
			{
				return false;
			}
			AddEvent(EBattleEventType::EffectPrevented,
				EBattleEffectExecutionOutcome::Prevented, VictimSource)
				.AffectedConditionId = StatusId;
			return true;
		}

		const FBattleEffectHookResult AppliedStatus = ApplyCondition(StatusEffect, Victim);
		FBattleAbilityItemEffectRequest AbilityRequest;
		if (AppliedStatus.Outcome != EBattleEffectExecutionOutcome::Applied
			|| !AppliedStatus.bStateMutated
			|| !TryGetAbilityEffectRequest(Holder, Phase, HookPoint, AbilityRequest)
			|| !TryRecordAbilityActivation(
				AbilityRequest, EBattleAbilityItemActivationOutcome::Applied, Holder))
		{
			return false;
		}
		FBattleEffectExecutionEvent& StatusEvent = AddEvent(
			EBattleEventType::StatusChanged, EBattleEffectExecutionOutcome::Applied, Source);
		StatusEvent.AffectedConditionId = StatusId;
		StatusEvent.NumericBefore = 0;
		StatusEvent.NumericAfter = 1;
		StatusEvent.NumericDelta = 1;

		if (!TryApplySynchronize(Victim, Holder.BattlerId, StatusId))
		{
			return false;
		}
		// Static predates the immediate update and keeps leaving it to the next checkpoint.
		if (Holder.AbilityId != FBattleAbilityRules::GetStaticId())
		{
			RunImmediateUpdate(Victim);
			return IsRuntimeValid();
		}
		return true;
	}

	bool FStateExecutionContext::TryApplyStatusAbilityReaction(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		return Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| TryApplySynchronize(Target, Request.UserBattlerId, Effect.ConditionId);
	}

	bool FStateExecutionContext::TryApplySynchronize(
		const FBattleResolvedTarget& HolderTarget,
		const FBattlerId InflicterId,
		const FConditionId& StatusId)
	{
		const FBattleBattlerState* Holder =
			FindBattler(HolderTarget.GetBattler().BattlerId);
		if (Holder == nullptr)
		{
			return false;
		}
		if (Holder->BattlerId == InflicterId
			|| !FBattleAbilityRules::ShouldSynchronizePassStatus(
				Holder->AbilityId, Holder->bAbilitySuppressed, StatusId))
		{
			return true;
		}
		const FBattleBattlerState* Inflicter = FindBattler(InflicterId);
		const FBattleActivePositionState* InflicterActive = FindActiveForBattler(InflicterId);
		if (Inflicter == nullptr || InflicterActive == nullptr || !InflicterActive->bAvailable
			|| Inflicter->CurrentHP <= 0 || Inflicter->bFainted
			|| Inflicter->MajorStatusId.IsValid())
		{
			return true;
		}
		FBattleBattlerTarget InflicterFacts;
		InflicterFacts.BattlerId = Inflicter->BattlerId;
		InflicterFacts.ActiveSlotId = InflicterActive->ActiveSlotId;
		FBattleResolvedTarget InflicterTarget;
		return FBattleResolvedTarget::TryCreateBattler(InflicterFacts, InflicterTarget)
			&& TryInflictStatusByAbility(
				*Holder, InflicterTarget, StatusId,
				EBattleTriggerPhase::AfterHit, EBattleAbilityItemHookPoint::StatusApplication,
				TOptional<uint16>());
	}
}

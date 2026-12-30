#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryPreventStatusAbilityEffect(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		const bool bRecordPrimaryActivation,
		bool& bOutPrevented)
	{
		bOutPrevented = false;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Effect.Kind != EBattleMoveEffectKind::ApplyCondition)
		{
			return true;
		}
		const bool bFlinch = Effect.ConditionId == FBattleVolatileRules::GetFlinchId();
		const bool bVolatile = Effect.ConditionId == FBattleVolatileRules::GetConfusionId()
			|| Effect.ConditionId == FBattleVolatileRules::GetTauntId();
		const bool bStatus = FBattleMajorStatusRules::IsCanonical(Effect.ConditionId);
		if (!bFlinch && !bVolatile && !bStatus)
		{
			return true;
		}
		const FBattleBattlerState* Defender = FindBattler(Target.GetBattler().BattlerId);
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		const FBattleActivePositionState* Active = Defender != nullptr
			? FindActiveForBattler(Defender->BattlerId) : nullptr;
		if (Defender == nullptr || User == nullptr || Active == nullptr
			|| !Active->bAvailable
			|| Active->ActiveSlotId != Target.GetBattler().ActiveSlotId)
		{
			return false;
		}
		const bool bLeafGuard = Defender->AbilityId == FBattleAbilityRules::GetLeafGuardId();
		const bool bHolderCanPrevent = bFlinch
			? Defender->AbilityId == FBattleAbilityRules::GetInnerFocusId()
			: bVolatile
				? FBattleAbilityRules::ShouldPreventVolatileByAbility(
					Defender->AbilityId, Effect.ConditionId, false, false)
				: bLeafGuard || FBattleAbilityRules::ShouldPreventMajorStatusByAbility(
					Defender->AbilityId, Effect.ConditionId, false, false);
		if (!bHolderCanPrevent)
		{
			return true;
		}
		bool bSunEffective = false;
		if (bLeafGuard && !TryIsSunEffectiveFor(*Active, bSunEffective))
		{
			return false;
		}
		const EBattleAbilityItemHookPoint HookPoint = bStatus
			? EBattleAbilityItemHookPoint::StatusApplication
			: EBattleAbilityItemHookPoint::EffectApplication;
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		if (!FBattleAbilityRules::TryGetHookDefinitionsForPhase(
				Defender->AbilityId, EBattleTriggerPhase::AfterHit, Hooks))
		{
			return false;
		}
		const FBattleAbilityItemHookDefinition* Hook = Hooks.FindByPredicate(
			[HookPoint](const FBattleAbilityItemHookDefinition& Candidate)
			{
				return Candidate.HookPoint == HookPoint;
			});
		if (Hook == nullptr)
		{
			return false;
		}
		const bool bIgnored = Active->ActiveSlotId.GetSide()
			!= Request.UserSlotId.GetSide()
			&& FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
				User->AbilityId, User->bAbilitySuppressed,
				Defender->AbilityId, *Hook);
		bOutPrevented = bFlinch
			? FBattleAbilityRules::ShouldInnerFocusPreventFlinch(
				Defender->AbilityId, Defender->bAbilitySuppressed, bIgnored)
			: bVolatile
				? FBattleAbilityRules::ShouldPreventVolatileByAbility(
					Defender->AbilityId, Effect.ConditionId,
					Defender->bAbilitySuppressed, bIgnored)
				: FBattleAbilityRules::ShouldPreventMajorStatusByAbility(
					Defender->AbilityId, Effect.ConditionId,
					Defender->bAbilitySuppressed, bIgnored)
					|| FBattleAbilityRules::ShouldLeafGuardPreventMajorStatus(
						Defender->AbilityId, Defender->bAbilitySuppressed,
						bIgnored, bSunEffective);
		if (bOutPrevented && bRecordPrimaryActivation)
		{
			FBattleAbilityItemEffectRequest AbilityRequest;
			if (!TryGetAbilityEffectRequest(*Defender,
						EBattleTriggerPhase::AfterHit, HookPoint, AbilityRequest)
				|| !TryRecordAbilityActivation(AbilityRequest,
						EBattleAbilityItemActivationOutcome::Applied, *Defender))
			{
				return false;
			}
		}
		return true;
	}

	bool FStateExecutionContext::TryIsSunEffectiveFor(
		const FBattleActivePositionState& Active,
		bool& bOutSunEffective)
	{
		bOutSunEffective = false;
		const FConditionId WeatherId = GetWeatherId();
		if (WeatherId != FBattleFieldSideConditionRules::GetSunId())
		{
			return true;
		}
		return TryIsFieldSideConditionActiveForPhase(
			WeatherId, TOptional<EBattleSide>(), EBattleTriggerPhase::BeforeDamage,
			Active.ActiveSlotId, bOutSunEffective);
	}

	bool FStateExecutionContext::TryCureVolatileByAbility(
		FBattleBattlerState& Battler,
		const FBattleResolvedTarget& Target)
	{
		// Own Tempo and Oblivious shed a volatile they hold (Mold Breaker let it land).
		for (const FConditionId& VolatileId :
			{FBattleVolatileRules::GetConfusionId(), FBattleVolatileRules::GetTauntId()})
		{
			const bool bHeld = Battler.Volatiles.ContainsByPredicate(
				[&VolatileId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == VolatileId;
				});
			if (!bHeld || !FBattleAbilityRules::ShouldPreventVolatileByAbility(
					Battler.AbilityId, VolatileId, Battler.bAbilitySuppressed, false))
			{
				continue;
			}
			FBattleAbilityItemEffectRequest AbilityRequest;
			FBattleEventTarget EventTarget;
			const FBattleActivePositionState* Active = FindActiveForBattler(Battler.BattlerId);
			if (ExecutionResult == nullptr || Active == nullptr
				|| !Active->bAvailable
				|| !TryBuildEventTarget(Target, EventTarget)
				|| !TryCleanupVolatile(Battler, VolatileId, EBattleTriggerCleanupReason::Removal)
				|| !TryGetAbilityEffectRequest(Battler, EBattleTriggerPhase::AfterHit,
					EBattleAbilityItemHookPoint::EffectApplication, AbilityRequest)
				|| !TryRecordAbilityActivation(AbilityRequest,
					EBattleAbilityItemActivationOutcome::Applied, Battler))
			{
				return false;
			}
			Battler.Volatiles.RemoveAll(
				[&VolatileId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == VolatileId;
				});
			FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
			Event.Type = EBattleEventType::StatusChanged;
			Event.Cause = EBattleEventCause::Rule;
			Event.Outcome = EBattleEffectExecutionOutcome::Applied;
			Event.Targets.Add(EventTarget);
			Event.AffectedConditionId = VolatileId;
			Event.NumericBefore = 1;
			Event.NumericAfter = 0;
			Event.NumericDelta = -1;
			FBattleEventSource Source;
			Source.TrainerId = Battler.TrainerId;
			Source.BattlerId = Battler.BattlerId;
			Source.ActiveSlotId = Active->ActiveSlotId;
			Source.DefinitionId = Battler.AbilityId.GetDefinitionId();
			Event.SourceOverride = Source;
		}
		return true;
	}

	bool FStateExecutionContext::TryCureStatusByAbility(
		FBattleBattlerState& Battler,
		const FBattleResolvedTarget& Target,
		const EBattleTriggerPhase Phase)
	{
		if (Phase == EBattleTriggerPhase::AfterHit
			&& !TryCureVolatileByAbility(Battler, Target))
		{
			return false;
		}
		if (!FBattleAbilityRules::ShouldCureMajorStatusByAbility(
				Battler.AbilityId, Battler.MajorStatusId,
				Battler.bAbilitySuppressed))
		{
			return true;
		}
		const FConditionId RemovedStatus = Battler.MajorStatusId;
		FBattleAbilityItemEffectRequest AbilityRequest;
		FBattleEventTarget EventTarget;
		const FBattleActivePositionState* Active = FindActiveForBattler(Battler.BattlerId);
		if (ExecutionResult == nullptr || Active == nullptr
			|| !Active->bAvailable
			|| !TryBuildEventTarget(Target, EventTarget)
			|| !TryCleanupCanonicalStatus(Battler)
			|| (RemovedStatus == FBattleMajorStatusRules::GetSleepId()
				&& !TryClearNightmareVolatile(Battler))
			|| !TryGetAbilityEffectRequest(Battler,
					Phase,
					EBattleAbilityItemHookPoint::EffectApplication,
					AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
					EBattleAbilityItemActivationOutcome::Applied, Battler))
		{
			return false;
		}
		Battler.MajorStatusId = FConditionId();
		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::StatusChanged;
		Event.Cause = EBattleEventCause::Rule;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(EventTarget);
		Event.AffectedConditionId = RemovedStatus;
		Event.NumericBefore = 1;
		Event.NumericAfter = 0;
		Event.NumericDelta = -1;
		FBattleEventSource Source;
		Source.TrainerId = Battler.TrainerId;
		Source.BattlerId = Battler.BattlerId;
		Source.ActiveSlotId = Active->ActiveSlotId;
		Source.DefinitionId = Battler.AbilityId.GetDefinitionId();
		Event.SourceOverride = Source;
		return true;
	}
}

#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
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
		const bool bStatus = Effect.ConditionId == FBattleMajorStatusRules::GetParalysisId()
			|| Effect.ConditionId == FBattleMajorStatusRules::GetSleepId();
		if (!bFlinch && !bStatus)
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
		if ((bFlinch && Defender->AbilityId != FBattleAbilityRules::GetInnerFocusId())
			|| (bStatus && Defender->AbilityId != FBattleAbilityRules::GetLimberId()
				&& Defender->AbilityId != FBattleAbilityRules::GetVitalSpiritId()))
		{
			return true;
		}
		const EBattleAbilityItemHookPoint HookPoint = bFlinch
			? EBattleAbilityItemHookPoint::EffectApplication
			: EBattleAbilityItemHookPoint::StatusApplication;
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
			: FBattleAbilityRules::ShouldPreventMajorStatusByAbility(
				Defender->AbilityId, Effect.ConditionId,
				Defender->bAbilitySuppressed, bIgnored);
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

	bool FStateExecutionContext::TryCureStatusByAbility(
		FBattleBattlerState& Battler,
		const FBattleResolvedTarget& Target,
		const EBattleTriggerPhase Phase)
	{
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

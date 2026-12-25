#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyCriticalAbilityReaction(
		const FBattleResolvedTarget& Target,
		const bool bActualCritical,
		const int64 ActualRemoved,
		const bool bAffectsSubstitute,
		const uint16 HitIndex)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return true;
		}
		FBattleBattlerState* Holder = FindMutableBattler(Target.GetBattler().BattlerId);
		const FBattleActivePositionState* Active = Holder != nullptr
			? FindActiveForBattler(Holder->BattlerId) : nullptr;
		if (Holder == nullptr || Active == nullptr || !Active->bAvailable
			|| Active->ActiveSlotId != Target.GetBattler().ActiveSlotId)
		{
			return false;
		}
		int32 Stage = 0;
		if (!Holder->Stages.TryGetStage(EBattleStat::Attack, Stage))
		{
			return false;
		}
		const bool bReachedLivingHolder = DidHitReachHolder(ActualRemoved, bAffectsSubstitute)
			&& Holder->CurrentHP > 0
			&& !Holder->bFainted && !Holder->bCaptured && !Holder->bRemoved;
		int32 Boost = 0;
		if (!FBattleAbilityRules::TryGetAngerPointAttackDelta(
				Holder->AbilityId, Holder->bAbilitySuppressed,
				bActualCritical, bReachedLivingHolder, Stage, Boost))
		{
			return false;
		}
		if (Boost == 0)
		{
			return true;
		}
		const FBattleStatStageChangeResult Change =
			Holder->Stages.ApplyChange(EBattleStat::Attack, Boost);
		FBattleAbilityItemEffectRequest AbilityRequest;
		FBattleEventTarget EventTarget;
		if (Change.Outcome != EBattleStatStageChangeOutcome::Applied
			|| ExecutionResult == nullptr
			|| !TryBuildEventTarget(Target, EventTarget)
			|| !TryGetAbilityEffectRequest(*Holder,
				EBattleTriggerPhase::AfterDamage,
				EBattleAbilityItemHookPoint::AfterDamage,
				AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, *Holder))
		{
			return false;
		}
		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::StatStageChanged;
		Event.Cause = EBattleEventCause::Rule;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(EventTarget);
		Event.AffectedStat = EBattleStat::Attack;
		Event.NumericBefore = Change.PreviousStage;
		Event.NumericAfter = Change.NewStage;
		Event.NumericDelta = Change.AppliedDelta;
		Event.HitIndex = HitIndex;
		FBattleEventSource AbilitySource;
		AbilitySource.TrainerId = Holder->TrainerId;
		AbilitySource.BattlerId = Holder->BattlerId;
		AbilitySource.ActiveSlotId = Active->ActiveSlotId;
		AbilitySource.DefinitionId = Holder->AbilityId.GetDefinitionId();
		Event.SourceOverride = AbilitySource;
		return true;
	}
}

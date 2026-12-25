#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyStatDropAbilityReaction(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		const int32 AppliedDelta,
		const uint16 HitIndex)
	{
		(void)Effect;
		return TryApplyStatDropReactionAfterExternalDrop(
			Target, AppliedDelta, Request.UserSlotId.GetSide(),
			EBattleTriggerPhase::AfterHit, HitIndex);
	}

	bool FStateExecutionContext::TryApplyStatDropReactionAfterExternalDrop(
		const FBattleResolvedTarget& Target,
		const int32 AppliedDelta,
		const TOptional<EBattleSide> SourceSide,
		const EBattleTriggerPhase Phase,
		const uint16 HitIndex)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| AppliedDelta >= 0)
		{
			return true;
		}
		FBattleBattlerState* Holder = FindMutableBattler(Target.GetBattler().BattlerId);
		const FBattleActivePositionState* Active = Holder != nullptr
			? FindActiveForBattler(Holder->BattlerId) : nullptr;
		if (Holder == nullptr || Active == nullptr
			|| !Active->bAvailable
			|| Active->ActiveSlotId != Target.GetBattler().ActiveSlotId)
		{
			return false;
		}
		FBattleAbilityStatChange Boost;
		if (!FBattleAbilityRules::TryGetStatDropReaction(
				Holder->AbilityId, AppliedDelta, Holder->Stages,
				SourceSide.IsSet()
					&& Active->ActiveSlotId.GetSide() != SourceSide.GetValue(),
				Holder->bAbilitySuppressed, Boost))
		{
			return false;
		}
		if (Boost.Delta == 0)
		{
			return true;
		}
		const FBattleStatStageChangeResult Change =
			Holder->Stages.ApplyChange(Boost.Stat, Boost.Delta);
		FBattleAbilityItemEffectRequest AbilityRequest;
		FBattleEventTarget EventTarget;
		if (Change.Outcome != EBattleStatStageChangeOutcome::Applied
			|| ExecutionResult == nullptr
			|| !TryBuildEventTarget(Target, EventTarget)
			|| !TryGetAbilityEffectRequest(*Holder,
				Phase,
				Phase == EBattleTriggerPhase::SwitchIn
					? EBattleAbilityItemHookPoint::SwitchIn
					: EBattleAbilityItemHookPoint::EffectApplication,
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
		Event.AffectedStat = Boost.Stat;
		Event.NumericBefore = Change.PreviousStage;
		Event.NumericAfter = Change.NewStage;
		Event.NumericDelta = Change.AppliedDelta;
		if (HitIndex > 0)
		{
			Event.HitIndex = HitIndex;
			Event.HitCount = HitIndex;
		}
		FBattleEventSource AbilitySource;
		AbilitySource.TrainerId = Holder->TrainerId;
		AbilitySource.BattlerId = Holder->BattlerId;
		AbilitySource.ActiveSlotId = Active->ActiveSlotId;
		AbilitySource.DefinitionId = Holder->AbilityId.GetDefinitionId();
		Event.SourceOverride = AbilitySource;
		return true;
	}
}

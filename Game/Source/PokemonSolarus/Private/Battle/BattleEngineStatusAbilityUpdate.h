#pragma once

#include "BattleStatusAbilityCure.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineTriggerRuntime.h"

namespace BattleEngineStatusAbilityUpdate
{
	template <typename TState>
	bool TryAppendCureActivation(
		TState& State,
		const FBattleBattlerState& Battler,
		const EBattleTriggerPhase Phase,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events,
		const FBattleEventTarget& Target)
	{
		using namespace BattleEngineEventsPrivate;
		using namespace BattleEngineTriggerRuntimePrivate;
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		if (!FBattleAbilityRules::TryGetHookDefinitionsForPhase(
				Battler.AbilityId, Phase, Hooks))
		{
			return false;
		}
		const FBattleAbilityItemHookDefinition* CureHook = Hooks.FindByPredicate(
			[](const FBattleAbilityItemHookDefinition& Hook)
			{
				return Hook.HookPoint == EBattleAbilityItemHookPoint::EffectApplication;
			});
		if (CureHook == nullptr)
		{
			return false;
		}
		TArray<FBattleTriggerEffectRequest> Requests;
		const TArray<FBattlerId> Owners{Battler.BattlerId};
		if (!TryDispatchAbilityPhase(State, Owners, Phase, Requests))
		{
			return false;
		}
		const FBattleTriggerEffectRequest* Request = Requests.FindByPredicate(
			[&Battler, CureHook](const FBattleTriggerEffectRequest& Candidate)
			{
				return Candidate.SourceDefinition.Kind
						== EBattleTriggerSourceDefinitionKind::Ability
					&& Candidate.SourceDefinition.AbilityId == Battler.AbilityId
					&& Candidate.EffectId == CureHook->TriggerRule.EffectId;
			});
		if (Request == nullptr)
		{
			return false;
		}
		TOptional<FBattleAbilityItemActivationFact> Fact;
		if (!TryRecordAbilityActivation(
				State, *Request, EBattleAbilityItemActivationOutcome::Applied, Fact))
		{
			return false;
		}
		if (Fact.IsSet())
		{
			Events.Add(MakeAbilityActivationEvent(
				State, ResolutionId, ActionId, ActionKind,
				*Request, Fact.GetValue(), &Target));
		}
		return true;
	}

	template <typename TState>
	bool TryCureBeforeItemOrAction(
		TState& State,
		const FBattlerId BattlerId,
		const EBattleTriggerPhase Phase,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		using namespace BattleEngineCommonPrivate;
		using namespace BattleEngineEventsPrivate;
		using namespace BattleEngineTriggerRuntimePrivate;
		FBattleBattlerState* Battler = State.FindMutableBattler(BattlerId);
		const FBattleActivePositionState* Active = Battler != nullptr
			? FindActiveForBattler(State, BattlerId) : nullptr;
		if (Battler == nullptr || Active == nullptr || !Active->bAvailable)
		{
			return false;
		}
		FBattleStatusAbilityCurePlan Plan;
		if (!BattleStatusAbilityCure::TryPrepare(*Battler, Plan))
		{
			return false;
		}
		if (!Plan.bApplies)
		{
			return true;
		}
		FBattleEventTarget Target;
		Target.TrainerId = Battler->TrainerId;
		Target.BattlerId = BattlerId;
		Target.ActiveSlotId = Active->ActiveSlotId;
		if (!TryAppendCureActivation(
				State, *Battler, Phase,
				ResolutionId, ActionId, ActionKind, Events, Target)
			|| !TryCleanupMajorStatusTriggers(
				State, Plan.StatusId, BattlerId,
				EBattleTriggerCleanupReason::Removal)
			|| (Plan.StatusId == FBattleMajorStatusRules::GetSleepId()
				&& !TryClearNightmareOnWake(State, *Battler)))
		{
			return false;
		}
		Battler->MajorStatusId = FConditionId();
		FBattleEventSource Source;
		Source.TrainerId = Battler->TrainerId;
		Source.BattlerId = BattlerId;
		Source.ActiveSlotId = Active->ActiveSlotId;
		Source.DefinitionId = Plan.AbilityId.GetDefinitionId();
		Events.Add(MakeRuleMutationEvent(
			State, ResolutionId, EBattleEventType::StatusChanged,
			ActionKind, Source, Target, 1, 0, -1));
		return true;
	}
}

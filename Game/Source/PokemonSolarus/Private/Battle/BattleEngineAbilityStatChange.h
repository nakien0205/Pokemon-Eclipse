#pragma once

#include "Battle/BattleAbility.h"
#include "Battle/BattleStatStages.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineTriggerRuntime.h"

/** One active battler's ability changes that battler's own stat stage outside move execution. */
namespace BattleEngineAbilityStatChange
{
	/** Publishes the stage event of a change the holder's ability already applied. */
	template <typename TState>
	void AppendStageEvent(
		TState& State,
		const FBattleBattlerState& Holder,
		const FBattleActivePositionState& Active,
		const EBattleStat Stat,
		const FBattleStatStageChangeResult& Change,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		FBattleEventTarget Target;
		Target.TrainerId = Holder.TrainerId;
		Target.BattlerId = Holder.BattlerId;
		Target.ActiveSlotId = Active.ActiveSlotId;
		FBattleEventSource Source;
		Source.TrainerId = Holder.TrainerId;
		Source.BattlerId = Holder.BattlerId;
		Source.ActiveSlotId = Active.ActiveSlotId;
		Source.DefinitionId = Holder.AbilityId.GetDefinitionId();
		Events.Add(BattleEngineEventsPrivate::MakeRuleMutationEvent(
			State, ResolutionId, EBattleEventType::StatStageChanged, ActionKind,
			Source, Target, Change.PreviousStage, Change.NewStage, Change.AppliedDelta,
			TOptional<EBattleStat>(Stat), ActionId));
	}

	/**
	 * Applies a change through the holder's hook for Phase: activation first, then the stage
	 * event. A stat already at its limit changes and publishes nothing.
	 */
	template <typename TState>
	bool TryApply(
		TState& State,
		const FBattlerId HolderId,
		const FBattleAbilityStatChange& Requested,
		const EBattleTriggerPhase Phase,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		FBattleBattlerState* Holder = State.FindMutableBattler(HolderId);
		const FBattleActivePositionState* Active = Holder != nullptr
			? BattleEngineCommonPrivate::FindActiveForBattler(State, HolderId) : nullptr;
		if (Holder == nullptr || Active == nullptr || !Active->bAvailable)
		{
			return false;
		}
		const FBattleStatStageChangeResult Change =
			Holder->Stages.ApplyChange(Requested.Stat, Requested.Delta);
		if (Change.Outcome != EBattleStatStageChangeOutcome::Applied)
		{
			return Change.Outcome == EBattleStatStageChangeOutcome::Blocked;
		}
		FBattleEventTarget Target;
		Target.TrainerId = Holder->TrainerId;
		Target.BattlerId = Holder->BattlerId;
		Target.ActiveSlotId = Active->ActiveSlotId;
		if (!BattleEngineEventsPrivate::TryAppendAbilityActivationForPhase(
				State, HolderId, Phase, EBattleAbilityItemActivationOutcome::Applied,
				ResolutionId, ActionId, ActionKind, Events, &Target))
		{
			return false;
		}
		AppendStageEvent(State, *Holder, *Active, Requested.Stat, Change,
			ResolutionId, ActionId, ActionKind, Events);
		return true;
	}
}

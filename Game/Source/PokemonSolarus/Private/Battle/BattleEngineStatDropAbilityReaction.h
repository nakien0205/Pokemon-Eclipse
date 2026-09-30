#pragma once

#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineTriggerRuntime.h"

namespace BattleEngineStatDropAbilityReaction
{
	template <typename TState>
	bool TryApplyCompetitiveAfterDrop(
		TState& State,
		const FBattlerId TargetId,
		const int32 AppliedDrop,
		const TOptional<EBattleSide> SourceSide,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		using namespace BattleEngineCommonPrivate;
		using namespace BattleEngineEventsPrivate;
		FBattleBattlerState* Holder = State.FindMutableBattler(TargetId);
		const FBattleActivePositionState* Active = Holder != nullptr
			? FindActiveForBattler(State, TargetId) : nullptr;
		if (Holder == nullptr || Active == nullptr || !Active->bAvailable)
		{
			return false;
		}
		int32 CurrentStage = 0;
		if (!Holder->Stages.TryGetStage(EBattleStat::SpecialAttack, CurrentStage))
		{
			return false;
		}
		int32 Boost = 0;
		const bool bOpponent = SourceSide.IsSet()
			&& SourceSide.GetValue() != Active->ActiveSlotId.GetSide();
		if (!FBattleAbilityRules::TryGetCompetitiveSpecialAttackDelta(
				Holder->AbilityId, AppliedDrop, CurrentStage,
				bOpponent, Holder->bAbilitySuppressed, Boost))
		{
			return false;
		}
		if (Boost <= 0)
		{
			return true;
		}
		const FBattleStatStageChangeResult Change =
			Holder->Stages.ApplyChange(EBattleStat::SpecialAttack, Boost);
		if (Change.Outcome != EBattleStatStageChangeOutcome::Applied)
		{
			return false;
		}
		FBattleEventTarget Target;
		Target.TrainerId = Holder->TrainerId;
		Target.BattlerId = Holder->BattlerId;
		Target.ActiveSlotId = Active->ActiveSlotId;
		if (!TryAppendAbilityActivationForPhase(
				State, TargetId, EBattleTriggerPhase::SwitchIn,
				EBattleAbilityItemActivationOutcome::Applied,
				ResolutionId, ActionId, ActionKind, Events, &Target))
		{
			return false;
		}
		FBattleEventSource AbilitySource;
		AbilitySource.TrainerId = Holder->TrainerId;
		AbilitySource.BattlerId = Holder->BattlerId;
		AbilitySource.ActiveSlotId = Active->ActiveSlotId;
		AbilitySource.DefinitionId = Holder->AbilityId.GetDefinitionId();
		Events.Add(MakeRuleMutationEvent(
			State, ResolutionId, EBattleEventType::StatStageChanged,
			ActionKind, AbilitySource, Target,
			Change.PreviousStage, Change.NewStage, Change.AppliedDelta));
		return true;
	}
}

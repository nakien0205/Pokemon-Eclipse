#pragma once

#include "BattleEngineAbilityStatChange.h"

namespace BattleEngineStatDropAbilityReaction
{
	/** Competitive and Defiant answer one stat drop an opponent caused on entry. */
	template <typename TState>
	bool TryApplyAfterDrop(
		TState& State,
		const FBattlerId TargetId,
		const int32 AppliedDrop,
		const TOptional<EBattleSide> SourceSide,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		const FBattleBattlerState* Holder = State.FindBattler(TargetId);
		const FBattleActivePositionState* Active = Holder != nullptr
			? BattleEngineCommonPrivate::FindActiveForBattler(State, TargetId) : nullptr;
		if (Holder == nullptr || Active == nullptr || !Active->bAvailable)
		{
			return false;
		}
		const bool bOpponent = SourceSide.IsSet()
			&& SourceSide.GetValue() != Active->ActiveSlotId.GetSide();
		FBattleAbilityStatChange Boost;
		if (!FBattleAbilityRules::TryGetStatDropReaction(
				Holder->AbilityId, AppliedDrop, Holder->Stages,
				bOpponent, Holder->bAbilitySuppressed, Boost))
		{
			return false;
		}
		return Boost.Delta <= 0 || BattleEngineAbilityStatChange::TryApply(
			State, TargetId, Boost, EBattleTriggerPhase::SwitchIn,
			ResolutionId, ActionId, ActionKind, Events);
	}
}

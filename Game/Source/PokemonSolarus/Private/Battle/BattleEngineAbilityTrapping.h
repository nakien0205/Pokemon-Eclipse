#pragma once

#include "BattleEngineCommon.h"

namespace BattleEngineAbilityTrapping
{
	// Evaluates the current active holders; no trap state is persisted.
	bool IsLiveArenaTrapHolder(const FBattleBattlerState& Holder);
	FDefinitionId GetSelectionTrapRuleId();

	template <typename TState>
	bool TryIsTrappedByArenaTrap(
		const TState& State,
		const FBattleBattlerState& Target,
		bool& bOutTrapped)
	{
		bOutTrapped = false;
		const FBattleActivePositionState* TargetActive =
			BattleEngineCommonPrivate::FindActiveForBattler(State, Target.BattlerId);
		const FBattleSpeciesFormDefinition* Species =
			State.Catalog.FindSpeciesForm(Target.SpeciesFormId);
		if (TargetActive == nullptr || Species == nullptr)
		{
			return false;
		}
		bool bGrounded = false;
		if (!BattleEngineCommonPrivate::TryResolveGrounded(
				State, Target, bGrounded))
		{
			return false;
		}
		const bool bGhost = Species->PrimaryType == EPokemonType::Ghost
			|| Species->SecondaryType == EPokemonType::Ghost;
		for (const FBattleActivePositionState& Active : State.ActivePositions)
		{
			if (!Active.bAvailable || !Active.BattlerId.IsValid()
				|| Active.ActiveSlotId.GetSide()
					== TargetActive->ActiveSlotId.GetSide())
			{
				continue;
			}
			const FBattleBattlerState* Holder = State.FindBattler(Active.BattlerId);
			if (Holder == nullptr)
			{
				return false;
			}
			if (FBattleAbilityRules::ShouldArenaTrapPreventExit(
					Holder->AbilityId, Holder->bAbilitySuppressed,
					IsLiveArenaTrapHolder(*Holder), true, bGrounded, bGhost))
			{
				bOutTrapped = true;
				return true;
			}
		}
		return true;
	}
}

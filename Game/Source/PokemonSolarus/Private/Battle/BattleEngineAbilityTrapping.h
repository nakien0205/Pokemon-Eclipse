#pragma once

#include "BattleEngineCommon.h"

namespace BattleEngineAbilityTrapping
{
	// Evaluates the current active holders; no trap state is persisted.
	bool IsLiveTrapHolder(const FBattleBattlerState& Holder);
	FDefinitionId GetSelectionTrapRuleId();

	/** Arena Trap holds grounded opponents and Magnet Pull Steel types; Ghost types always leave. */
	template <typename TState>
	bool TryIsTrappedByAbility(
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
		const bool bSteel = Species->PrimaryType == EPokemonType::Steel
			|| Species->SecondaryType == EPokemonType::Steel;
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
					IsLiveTrapHolder(*Holder), true, bGrounded, bGhost)
				|| FBattleAbilityRules::ShouldMagnetPullPreventExit(
					Holder->AbilityId, Holder->bAbilitySuppressed,
					IsLiveTrapHolder(*Holder), true, bSteel, bGhost))
			{
				bOutTrapped = true;
				return true;
			}
		}
		return true;
	}
}

#pragma once

#include "Battle/BattleAbility.h"
#include "BattleEngineTriggerRuntime.h"

/** Natural Cure and Regenerator on a battler about to leave the field. Both act without an event. */
namespace BattleEngineAbilitySwitchOut
{
	template <typename TState>
	bool TryApply(TState& State, FBattleBattlerState& Outgoing)
	{
		if (Outgoing.CurrentHP <= 0 || Outgoing.bFainted)
		{
			return true;
		}
		Outgoing.CurrentHP += FBattleAbilityRules::GetRegeneratorHealAmount(
			Outgoing.AbilityId, Outgoing.bAbilitySuppressed,
			Outgoing.CurrentHP, Outgoing.PermanentStats.MaxHP);
		if (!FBattleAbilityRules::ShouldNaturalCureOnSwitchOut(
				Outgoing.AbilityId, Outgoing.bAbilitySuppressed, Outgoing.MajorStatusId))
		{
			return true;
		}
		if (!BattleEngineTriggerRuntimePrivate::TryCleanupMajorStatusTriggers(
				State, Outgoing.MajorStatusId, Outgoing.BattlerId,
				EBattleTriggerCleanupReason::Removal))
		{
			return false;
		}
		Outgoing.MajorStatusId = FConditionId();
		return true;
	}
}

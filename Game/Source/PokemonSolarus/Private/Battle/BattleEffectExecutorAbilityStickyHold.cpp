#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"

// Sticky Hold (Gen VII): Knock Off, Thief, and Trick by another battler cannot take the
// living holder's item. The pure rule lives in BattleAbilityHeldItem.cpp.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryIsItemKeptByStickyHold(
		const FBattleBattlerState& Holder,
		bool& bOutKept) const
	{
		bOutKept = false;
		if (Holder.AbilityId != FBattleAbilityRules::GetStickyHoldId())
		{
			return true;
		}
		bool bIgnored = false;
		if (!TryIsAbilityHookIgnoredForMove(Holder, EBattleTriggerPhase::AfterHit,
				EBattleAbilityItemHookPoint::EffectApplication, bIgnored))
		{
			return false;
		}
		bOutKept = FBattleAbilityRules::ShouldStickyHoldKeepItem(
			Holder.AbilityId, Holder.bAbilitySuppressed, bIgnored,
			Holder.BattlerId != Request.UserBattlerId, Holder.CurrentHP);
		return true;
	}

	bool FStateExecutionContext::TryRecordStickyHoldActivation(const FBattleBattlerState& Holder)
	{
		FBattleAbilityItemEffectRequest AbilityRequest;
		return TryGetAbilityEffectRequest(Holder, EBattleTriggerPhase::AfterHit,
				EBattleAbilityItemHookPoint::EffectApplication, AbilityRequest)
			&& TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, Holder);
	}
}

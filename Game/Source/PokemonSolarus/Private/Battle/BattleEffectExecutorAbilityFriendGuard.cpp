#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"

// Friend Guard (Gen VII): move damage to the holder's ally is multiplied by 0.75, also
// when the holder itself deals it. The pure rule lives in BattleAbilityAllySupport.cpp.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryAppendFriendGuardModifiers(
		const FBattleBattlerState& Defender,
		const bool bActualDamageBuild,
		FBattleFinalDamageInput& InOutInput)
	{
		const FBattleActivePositionState* DefenderActive = FindActiveForBattler(Defender.BattlerId);
		if (DefenderActive == nullptr)
		{
			return false;
		}
		if (Defender.BattlerId == Request.UserBattlerId)
		{
			return true;
		}
		for (const FBattleActivePositionState& Position : ActivePositions)
		{
			const FBattleBattlerState* Holder = Position.bAvailable
				? FindBattler(Position.BattlerId)
				: nullptr;
			if (Holder == nullptr || Holder->BattlerId == Defender.BattlerId
				|| Position.ActiveSlotId.GetSide() != DefenderActive->ActiveSlotId.GetSide()
				|| Holder->AbilityId != FBattleAbilityRules::GetFriendGuardId()
				|| Holder->CurrentHP <= 0 || Holder->bFainted
				|| Holder->bCaptured || Holder->bRemoved)
			{
				continue;
			}
			bool bIgnored = false;
			if (!TryIsAbilityHookIgnoredForMove(*Holder, EBattleTriggerPhase::BeforeDamage,
					EBattleAbilityItemHookPoint::FinalDamage, bIgnored))
			{
				return false;
			}
			const int32 ModifierQ12 = FBattleAbilityRules::GetFriendGuardModifierQ12(
				Holder->AbilityId, Holder->bAbilitySuppressed, bIgnored);
			if (ModifierQ12 == FBattleAbilityRules::GetNeutralModifierQ12())
			{
				continue;
			}
			InOutInput.FinalModifiers.Add({Holder->AbilityId.GetDefinitionId(), ModifierQ12, false});
			FBattleAbilityItemEffectRequest AbilityRequest;
			if (bActualDamageBuild
				&& (!TryGetAbilityEffectRequest(*Holder, EBattleTriggerPhase::BeforeDamage,
						EBattleAbilityItemHookPoint::FinalDamage, AbilityRequest)
					|| !TryRecordAbilityActivation(AbilityRequest,
						EBattleAbilityItemActivationOutcome::Applied, *Holder)))
			{
				return false;
			}
		}
		return true;
	}
}

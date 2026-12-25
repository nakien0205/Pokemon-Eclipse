#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplySwitchOutAbility(FBattleBattlerState& Outgoing)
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
		if (!TryCleanupCanonicalStatus(Outgoing))
		{
			return false;
		}
		Outgoing.MajorStatusId = FConditionId();
		return true;
	}
}

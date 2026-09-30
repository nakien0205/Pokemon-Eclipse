#include "BattleStatusAbilityCure.h"

#include "Battle/BattleAbility.h"

namespace BattleStatusAbilityCure
{
	bool TryPrepare(
		const FBattleBattlerState& Battler,
		FBattleStatusAbilityCurePlan& OutPlan)
	{
		OutPlan = FBattleStatusAbilityCurePlan();
		if (Battler.CurrentHP <= 0 || Battler.bFainted
			|| Battler.bCaptured || Battler.bRemoved)
		{
			return true;
		}
		if (!FBattleAbilityRules::ShouldCureMajorStatusByAbility(
				Battler.AbilityId, Battler.MajorStatusId,
				Battler.bAbilitySuppressed))
		{
			return true;
		}
		OutPlan.StatusId = Battler.MajorStatusId;
		OutPlan.AbilityId = Battler.AbilityId;
		OutPlan.bApplies = true;
		return true;
	}
}

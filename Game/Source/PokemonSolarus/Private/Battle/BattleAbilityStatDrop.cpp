#include "Battle/BattleAbility.h"
#include "Battle/BattleStatStages.h"

bool FBattleAbilityRules::ShouldPreventStatDropByAbility(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored,
	const bool bOtherSource, const EBattleStat Stat, const int32 StageDelta)
{
	if (bSuppressed || bIgnored || !bOtherSource || StageDelta >= 0)
	{
		return false;
	}
	return AbilityId == GetClearBodyId()
		|| (AbilityId == GetHyperCutterId() && Stat == EBattleStat::Attack)
		|| (AbilityId == GetBigPecksId() && Stat == EBattleStat::Defense);
}

#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldSniperBoostCritical(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bActualCritical)
{
	return AbilityId == GetSniperId() && !bSuppressed && bActualCritical;
}

#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldRunAwayGuaranteeEscape(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bWildEncounter)
{
	return AbilityId == GetRunAwayId() && !bSuppressed && bWildEncounter;
}

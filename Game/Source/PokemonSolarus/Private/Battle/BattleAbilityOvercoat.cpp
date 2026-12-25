#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldOvercoatBlockMove(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bIgnored, const bool bPowderMove)
{
	return AbilityId == GetOvercoatId() && !bSuppressed && !bIgnored && bPowderMove;
}

bool FBattleAbilityRules::ShouldOvercoatPreventResidual(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bDamagingWeatherEffective)
{
	return AbilityId == GetOvercoatId() && !bSuppressed && bDamagingWeatherEffective;
}

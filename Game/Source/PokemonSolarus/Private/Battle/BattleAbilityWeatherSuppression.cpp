#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldSuppressWeather(
	const FAbilityId& AbilityId, const bool bSuppressed)
{
	return AbilityId == GetCloudNineId() && !bSuppressed;
}

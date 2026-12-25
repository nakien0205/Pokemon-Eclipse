#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldSoundproofBlockMove(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bIgnored, const bool bSoundMove)
{
	return AbilityId == GetSoundproofId() && !bSuppressed && !bIgnored && bSoundMove;
}

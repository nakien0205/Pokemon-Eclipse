#include "Battle/BattleAbility.h"

// Gen VII Damp: while a holder is active, no battler can use a self-fainting move
// (Self-Destruct, Explosion). A Mold Breaker user ignores it.

bool FBattleAbilityRules::ShouldDampPreventMove(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored,
	const bool bUserFaintsOnUse)
{
	return AbilityId == GetDampId() && !bSuppressed && !bIgnored && bUserFaintsOnUse;
}

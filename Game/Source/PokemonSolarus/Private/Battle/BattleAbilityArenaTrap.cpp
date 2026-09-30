#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldArenaTrapPreventExit(
	const FAbilityId& HolderAbilityId, const bool bHolderSuppressed,
	const bool bHolderActive, const bool bOpposingTarget,
	const bool bTargetGrounded, const bool bTargetGhost)
{
	return HolderAbilityId == GetArenaTrapId() && !bHolderSuppressed
		&& bHolderActive && bOpposingTarget && bTargetGrounded
		&& !bTargetGhost;
}

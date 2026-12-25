#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldMagnetPullPreventExit(
	const FAbilityId& HolderAbilityId, const bool bHolderSuppressed,
	const bool bHolderActive, const bool bOpposingTarget,
	const bool bTargetSteel, const bool bTargetGhost)
{
	return HolderAbilityId == GetMagnetPullId() && !bHolderSuppressed
		&& bHolderActive && bOpposingTarget && bTargetSteel
		&& !bTargetGhost;
}

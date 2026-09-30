#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::TryGetAngerPointAttackDelta(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bActualCritical, const bool bReachedLivingHolder,
	const int32 CurrentAttackStage, int32& OutDelta)
{
	OutDelta = 0;
	if (CurrentAttackStage < -6 || CurrentAttackStage > 6)
	{
		return false;
	}
	if (AbilityId == GetAngerPointId() && !bSuppressed
		&& bActualCritical && bReachedLivingHolder)
	{
		OutDelta = 6 - CurrentAttackStage;
	}
	return true;
}

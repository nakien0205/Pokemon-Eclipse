#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::TryGetCompetitiveSpecialAttackDelta(
	const FAbilityId& AbilityId, const int32 AppliedDrop,
	const int32 CurrentSpecialAttackStage, const bool bOpponentSource,
	const bool bSuppressed, int32& OutDelta)
{
	OutDelta = 0;
	if (CurrentSpecialAttackStage < -6 || CurrentSpecialAttackStage > 6)
	{
		return false;
	}
	if (AbilityId == GetCompetitiveId() && AppliedDrop < 0
		&& bOpponentSource && !bSuppressed)
	{
		OutDelta = FMath::Min(2, 6 - CurrentSpecialAttackStage);
	}
	return true;
}

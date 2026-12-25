#include "Battle/BattleAbility.h"

int32 FBattleAbilityRules::GetPressureExtraPP(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bHolderActive)
{
	return AbilityId == GetPressureId() && !bSuppressed && bHolderActive ? 1 : 0;
}

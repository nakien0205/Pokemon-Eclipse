#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"

bool FBattleAbilityRules::ShouldNaturalCureOnSwitchOut(
	const FAbilityId& AbilityId, const bool bSuppressed, const FConditionId& MajorStatusId)
{
	return AbilityId == GetNaturalCureId() && !bSuppressed
		&& FBattleMajorStatusRules::IsCanonical(MajorStatusId);
}

int32 FBattleAbilityRules::GetRegeneratorHealAmount(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const int32 CurrentHP, const int32 BaseMaximumHP)
{
	if (AbilityId != GetRegeneratorId() || bSuppressed
		|| CurrentHP <= 0 || CurrentHP >= BaseMaximumHP)
	{
		return 0;
	}
	return FMath::Min(FMath::Max(1, BaseMaximumHP / 3), BaseMaximumHP - CurrentHP);
}

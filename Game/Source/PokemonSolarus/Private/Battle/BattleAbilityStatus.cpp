#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"

bool FBattleAbilityRules::ShouldInnerFocusPreventFlinch(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored)
{
	return AbilityId == GetInnerFocusId() && !bSuppressed && !bIgnored;
}

bool FBattleAbilityRules::ShouldPreventMajorStatusByAbility(
	const FAbilityId& AbilityId, const FConditionId& StatusId,
	const bool bSuppressed, const bool bIgnored)
{
	if (bSuppressed || bIgnored)
	{
		return false;
	}
	return (AbilityId == GetLimberId()
			&& StatusId == FBattleMajorStatusRules::GetParalysisId())
		|| (AbilityId == GetVitalSpiritId()
			&& StatusId == FBattleMajorStatusRules::GetSleepId());
}

bool FBattleAbilityRules::ShouldCureMajorStatusByAbility(
	const FAbilityId& AbilityId, const FConditionId& StatusId,
	const bool bSuppressed)
{
	return ShouldPreventMajorStatusByAbility(
		AbilityId, StatusId, bSuppressed, false);
}

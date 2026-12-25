#include "Battle/BattleAbility.h"

int32 FBattleAbilityRules::GetSereneGraceChanceNumerator(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const int32 ChanceNumerator, const int32 ChanceDenominator)
{
	if (AbilityId != GetSereneGraceId() || bSuppressed || ChanceDenominator != 100
		|| ChanceNumerator < 1)
	{
		return ChanceNumerator;
	}
	return FMath::Min(100, ChanceNumerator * 2);
}

int32 FBattleAbilityRules::GetSkillLinkHitCount(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const int32 MinimumCount, const int32 MaximumCount)
{
	return AbilityId == GetSkillLinkId() && !bSuppressed && MinimumCount < MaximumCount
		? MaximumCount
		: 0;
}

bool FBattleAbilityRules::ShouldStenchAddFlinch(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bDamagingMove, const bool bMoveCanFlinch)
{
	return AbilityId == GetStenchId() && !bSuppressed && bDamagingMove && !bMoveCanFlinch;
}

bool FBattleAbilityRules::ShouldSheerForceRemoveSecondary(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bSecondaryEffect)
{
	return AbilityId == GetSheerForceId() && !bSuppressed && bSecondaryEffect;
}

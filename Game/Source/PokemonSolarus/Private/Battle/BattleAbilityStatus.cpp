#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"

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
		|| ((AbilityId == GetVitalSpiritId() || AbilityId == GetInsomniaId())
			&& StatusId == FBattleMajorStatusRules::GetSleepId())
		|| (AbilityId == GetImmunityId()
			&& (StatusId == FBattleMajorStatusRules::GetPoisonId()
				|| StatusId == FBattleMajorStatusRules::GetToxicId()))
		|| (AbilityId == GetWaterVeilId()
			&& StatusId == FBattleMajorStatusRules::GetBurnId());
}

bool FBattleAbilityRules::ShouldLeafGuardPreventMajorStatus(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bIgnored, const bool bSunEffective)
{
	return AbilityId == GetLeafGuardId() && !bSuppressed && !bIgnored && bSunEffective;
}

bool FBattleAbilityRules::ShouldSynchronizePassStatus(
	const FAbilityId& AbilityId, const bool bSuppressed, const FConditionId& StatusId)
{
	return AbilityId == GetSynchronizeId() && !bSuppressed
		&& (StatusId == FBattleMajorStatusRules::GetBurnId()
			|| StatusId == FBattleMajorStatusRules::GetParalysisId()
			|| StatusId == FBattleMajorStatusRules::GetPoisonId()
			|| StatusId == FBattleMajorStatusRules::GetToxicId());
}

bool FBattleAbilityRules::ShouldPreventVolatileByAbility(
	const FAbilityId& AbilityId, const FConditionId& VolatileId,
	const bool bSuppressed, const bool bIgnored)
{
	if (bSuppressed || bIgnored)
	{
		return false;
	}
	return (AbilityId == GetOwnTempoId()
			&& VolatileId == FBattleVolatileRules::GetConfusionId())
		|| (AbilityId == GetObliviousId()
			&& VolatileId == FBattleVolatileRules::GetTauntId());
}

bool FBattleAbilityRules::ShouldCureMajorStatusByAbility(
	const FAbilityId& AbilityId, const FConditionId& StatusId,
	const bool bSuppressed)
{
	return ShouldPreventMajorStatusByAbility(
		AbilityId, StatusId, bSuppressed, false);
}

int32 FBattleAbilityRules::GetSleepTurnsPerAction(
	const FAbilityId& AbilityId, const bool bSuppressed)
{
	return AbilityId == GetEarlyBirdId() && !bSuppressed ? 2 : 1;
}

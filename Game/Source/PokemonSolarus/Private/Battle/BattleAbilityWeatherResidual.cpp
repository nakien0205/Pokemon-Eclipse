#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::TryGetSolarPowerWeatherHPDelta(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bSunEffective,
	const int32 CurrentHP, const int32 BaseMaximumHP, int32& OutHPDelta)
{
	OutHPDelta = 0;
	if (BaseMaximumHP <= 0 || CurrentHP < 0 || CurrentHP > BaseMaximumHP)
	{
		return false;
	}
	if (AbilityId == GetSolarPowerId() && !bSuppressed && bSunEffective && CurrentHP > 0)
	{
		OutHPDelta = -FMath::Min(FMath::Max(1, BaseMaximumHP / 8), CurrentHP);
	}
	return true;
}

bool FBattleAbilityRules::TryGetRainDishWeatherHPDelta(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bRainEffective,
	const int32 CurrentHP, const int32 BaseMaximumHP, int32& OutHPDelta)
{
	OutHPDelta = 0;
	if (BaseMaximumHP <= 0 || CurrentHP < 0 || CurrentHP > BaseMaximumHP)
	{
		return false;
	}
	if (AbilityId == GetRainDishId() && !bSuppressed && bRainEffective && CurrentHP > 0)
	{
		OutHPDelta = FMath::Min(FMath::Max(1, BaseMaximumHP / 16), BaseMaximumHP - CurrentHP);
	}
	return true;
}

bool FBattleAbilityRules::TryGetIceBodyWeatherHPDelta(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bHailOrSnowEffective,
	const int32 CurrentHP, const int32 BaseMaximumHP, int32& OutHPDelta)
{
	OutHPDelta = 0;
	if (BaseMaximumHP <= 0 || CurrentHP < 0 || CurrentHP > BaseMaximumHP)
	{
		return false;
	}
	if (AbilityId == GetIceBodyId() && !bSuppressed && bHailOrSnowEffective && CurrentHP > 0)
	{
		OutHPDelta = FMath::Min(FMath::Max(1, BaseMaximumHP / 16), BaseMaximumHP - CurrentHP);
	}
	return true;
}

bool FBattleAbilityRules::ShouldHailAbilityPreventResidual(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bHailEffective)
{
	return (AbilityId == GetIceBodyId() || AbilityId == GetSnowCloakId())
		&& !bSuppressed && bHailEffective;
}

bool FBattleAbilityRules::ShouldSandForcePreventResidual(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bSandstormEffective)
{
	return AbilityId == GetSandForceId() && !bSuppressed && bSandstormEffective;
}

bool FBattleAbilityRules::ShouldSandRushPreventResidual(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bSandstormEffective)
{
	return AbilityId == GetSandRushId() && !bSuppressed && bSandstormEffective;
}

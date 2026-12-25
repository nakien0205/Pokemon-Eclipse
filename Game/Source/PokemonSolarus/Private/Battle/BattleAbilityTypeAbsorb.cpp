#include "Battle/BattleAbility.h"

// Gen VII type-absorbing abilities: Water Absorb (Water), Volt Absorb (Electric), and Dry
// Skin (Water, plus 1.25x Fire power against the holder and its rain/sun end-of-turn HP
// change). Pure rules: callers supply suppression, Mold Breaker, and weather facts.

bool FBattleAbilityRules::ShouldAbsorbMove(const FBattleAbilityProtectionFacts& Facts)
{
	if (Facts.bSuppressed || Facts.bIgnored)
	{
		return false;
	}
	const EBattleAbilityKind Kind = GetKind(Facts.AbilityId);
	return ((Kind == EBattleAbilityKind::WaterAbsorb || Kind == EBattleAbilityKind::DrySkin)
			&& Facts.MoveType == EPokemonType::Water)
		|| (Kind == EBattleAbilityKind::VoltAbsorb && Facts.MoveType == EPokemonType::Electric);
}

int32 FBattleAbilityRules::GetAbsorbHealAmount(const int32 BaseMaximumHP)
{
	return BaseMaximumHP <= 0 ? 0 : FMath::Max(1, BaseMaximumHP / 4);
}

int32 FBattleAbilityRules::GetDrySkinFirePowerModifierQ12(
	const FAbilityId& AbilityId, const EPokemonType MoveType,
	const bool bSuppressed, const bool bIgnored)
{
	const bool bApplies = AbilityId == GetDrySkinId() && !bSuppressed && !bIgnored
		&& MoveType == EPokemonType::Fire;
	return bApplies ? 5120 : GetNeutralModifierQ12();
}

bool FBattleAbilityRules::TryGetDrySkinWeatherHPDelta(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bRainEffective,
	const bool bSunEffective, const int32 CurrentHP, const int32 BaseMaximumHP,
	int32& OutHPDelta)
{
	OutHPDelta = 0;
	if (BaseMaximumHP <= 0 || CurrentHP < 0 || CurrentHP > BaseMaximumHP
		|| (bRainEffective && bSunEffective))
	{
		return false;
	}
	if (AbilityId != GetDrySkinId() || bSuppressed || CurrentHP == 0)
	{
		return true;
	}
	const int32 Eighth = FMath::Max(1, BaseMaximumHP / 8);
	if (bRainEffective)
	{
		OutHPDelta = FMath::Min(Eighth, BaseMaximumHP - CurrentHP);
	}
	else if (bSunEffective)
	{
		OutHPDelta = -FMath::Min(Eighth, CurrentHP);
	}
	return true;
}

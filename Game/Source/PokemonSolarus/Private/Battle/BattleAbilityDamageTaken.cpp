#include "Battle/BattleAbility.h"

#include "Battle/BattleMajorStatus.h"

// Gen VII defender abilities that change the damage their holder takes: Battle Armor and
// Shell Armor (no critical hits), Sturdy (full-HP knockout survival, one-hit knockout
// immunity), Multiscale (half damage at full HP), and Marvel Scale (1.5x Defense with a
// major status). Pure rules: callers supply suppression and Mold Breaker facts.

bool FBattleAbilityRules::ShouldBlockCriticalHit(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored)
{
	return (AbilityId == GetBattleArmorId() || AbilityId == GetShellArmorId())
		&& !bSuppressed && !bIgnored;
}

bool FBattleAbilityRules::ShouldSturdyPreventKnockout(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored,
	const bool bDirectMoveDamage, const int32 CurrentHP, const int32 BaseMaximumHP,
	const int32 IncomingDamage)
{
	return AbilityId == GetSturdyId() && !bSuppressed && !bIgnored && bDirectMoveDamage
		&& BaseMaximumHP > 1 && CurrentHP == BaseMaximumHP && IncomingDamage >= CurrentHP;
}

bool FBattleAbilityRules::ShouldSturdyBlockOneHitKnockout(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored,
	const bool bOneHitKnockoutMove)
{
	return AbilityId == GetSturdyId() && !bSuppressed && !bIgnored && bOneHitKnockoutMove;
}

int32 FBattleAbilityRules::GetMultiscaleModifierQ12(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored,
	const int32 CurrentHP, const int32 BaseMaximumHP)
{
	const bool bApplies = AbilityId == GetMultiscaleId() && !bSuppressed && !bIgnored
		&& BaseMaximumHP > 0 && CurrentHP == BaseMaximumHP;
	return bApplies ? GetNeutralModifierQ12() / 2 : GetNeutralModifierQ12();
}

int32 FBattleAbilityRules::GetMarvelScaleDefenseModifierQ12(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored,
	const FConditionId& MajorStatusId, const EBattleMoveCategory MoveCategory)
{
	const bool bApplies = AbilityId == GetMarvelScaleId() && !bSuppressed && !bIgnored
		&& MoveCategory == EBattleMoveCategory::Physical
		&& FBattleMajorStatusRules::IsCanonical(MajorStatusId);
	return bApplies ? 6144 : GetNeutralModifierQ12();
}

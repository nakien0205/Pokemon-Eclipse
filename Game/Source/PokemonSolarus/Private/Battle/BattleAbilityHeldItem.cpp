#include "Battle/BattleAbility.h"

// Pure Gen VII rules for abilities about held items: Sticky Hold, Unnerve, Harvest, Pickup.
// Unburden's Speed rule lives in BattleAbilitySpeed.cpp.

bool FBattleAbilityRules::ShouldStickyHoldKeepItem(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored,
	const bool bOtherSource, const int32 CurrentHP)
{
	return AbilityId == GetStickyHoldId() && !bSuppressed && !bIgnored
		&& bOtherSource && CurrentHP > 0;
}

bool FBattleAbilityRules::ShouldUnnerveStopBerry(
	const FAbilityId& AbilityId, const bool bSuppressed)
{
	return AbilityId == GetUnnerveId() && !bSuppressed;
}

bool FBattleAbilityRules::CanHarvestRestore(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bHoldsItem,
	const bool bLastConsumedIsBerry)
{
	return AbilityId == GetHarvestId() && !bSuppressed && !bHoldsItem && bLastConsumedIsBerry;
}

FDefinitionId FBattleAbilityRules::GetHarvestRulePurpose()
{
	FDefinitionId Purpose;
	const bool bCreated = FDefinitionId::TryCreate(
		FName(TEXT("Rule.Ability.Harvest")), Purpose);
	check(bCreated);
	return Purpose;
}

bool FBattleAbilityRules::CanPickupTake(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bHoldsItem)
{
	return AbilityId == GetPickupId() && !bSuppressed && !bHoldsItem;
}

FDefinitionId FBattleAbilityRules::GetPickupRulePurpose()
{
	FDefinitionId Purpose;
	const bool bCreated = FDefinitionId::TryCreate(
		FName(TEXT("Rule.Ability.Pickup")), Purpose);
	check(bCreated);
	return Purpose;
}

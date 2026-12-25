#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"

// Pure Gen VII rules for abilities that help the holder's ally: Friend Guard and Healer.

int32 FBattleAbilityRules::GetFriendGuardModifierQ12(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored)
{
	return AbilityId == GetFriendGuardId() && !bSuppressed && !bIgnored
		? 3072
		: GetNeutralModifierQ12();
}

bool FBattleAbilityRules::ShouldHealerRoll(
	const FAbilityId& AbilityId, const bool bSuppressed, const FConditionId& AllyMajorStatusId)
{
	return AbilityId == GetHealerId() && !bSuppressed
		&& FBattleMajorStatusRules::IsCanonical(AllyMajorStatusId);
}

FDefinitionId FBattleAbilityRules::GetHealerRulePurpose()
{
	FDefinitionId Purpose;
	const bool bCreated = FDefinitionId::TryCreate(
		FName(TEXT("Rule.Ability.Healer")), Purpose);
	check(bCreated);
	return Purpose;
}

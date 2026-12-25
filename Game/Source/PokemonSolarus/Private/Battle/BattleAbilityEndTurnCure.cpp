#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"

bool FBattleAbilityRules::ShouldShedSkinRoll(
	const FAbilityId& AbilityId, const bool bSuppressed, const FConditionId& MajorStatusId)
{
	return AbilityId == GetShedSkinId() && !bSuppressed
		&& FBattleMajorStatusRules::IsCanonical(MajorStatusId);
}

FDefinitionId FBattleAbilityRules::GetShedSkinRulePurpose()
{
	FDefinitionId Purpose;
	const bool bCreated = FDefinitionId::TryCreate(
		FName(TEXT("Rule.Ability.ShedSkin")), Purpose);
	check(bCreated);
	return Purpose;
}

bool FBattleAbilityRules::ShouldHydrationCure(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bRainEffective,
	const FConditionId& MajorStatusId)
{
	return AbilityId == GetHydrationId() && !bSuppressed && bRainEffective
		&& FBattleMajorStatusRules::IsCanonical(MajorStatusId);
}

#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldScrappyHitGhost(
	const FAbilityId& AbilityId, const bool bSuppressed, const EPokemonType MoveType)
{
	return AbilityId == GetScrappyId() && !bSuppressed
		&& (MoveType == EPokemonType::Normal || MoveType == EPokemonType::Fighting);
}

bool FBattleAbilityRules::ShouldInfiltratorBypass(
	const FAbilityId& AbilityId, const bool bSuppressed)
{
	return AbilityId == GetInfiltratorId() && !bSuppressed;
}

bool FBattleAbilityRules::ShouldUnawareIgnoreStages(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bIgnored)
{
	return AbilityId == GetUnawareId() && !bSuppressed && !bIgnored;
}

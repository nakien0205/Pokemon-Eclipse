#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldFlashFireConsumeHit(
	const FBattleAbilityProtectionFacts& Facts, const bool bTypeless)
{
	return Facts.AbilityId == GetFlashFireId()
		&& Facts.MoveType == EPokemonType::Fire
		&& Facts.bOpponentSource && !Facts.bSuppressed
		&& !Facts.bIgnored && !bTypeless;
}

bool FBattleAbilityRules::ShouldFlashFireBoostOffensiveStat(
	const FAbilityId& AbilityId, const EPokemonType MoveType,
	const bool bCharged, const bool bSuppressed, const bool bTypeless)
{
	return AbilityId == GetFlashFireId() && MoveType == EPokemonType::Fire
		&& bCharged && !bSuppressed && !bTypeless;
}

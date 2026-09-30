#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldShieldDustFilter(
	const FBattleAbilityProtectionFacts& Facts)
{
	return Facts.AbilityId == GetShieldDustId()
		&& Facts.bOpponentSource && Facts.bSecondary
		&& !Facts.bSuppressed && !Facts.bIgnored;
}

bool FBattleAbilityRules::ShouldLightningRodConsumeHit(
	const FBattleAbilityProtectionFacts& Facts)
{
	return Facts.AbilityId == GetLightningRodId()
		&& Facts.MoveType == EPokemonType::Electric
		&& Facts.bOpponentSource && !Facts.bSuppressed && !Facts.bIgnored;
}

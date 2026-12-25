#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::ShouldCursedBodyDraw(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bReachedHolder,
	const bool bStruggle, const bool bAttackerLiving, const bool bAttackerAlreadyDisabled)
{
	return AbilityId == GetCursedBodyId() && !bSuppressed && bReachedHolder
		&& !bStruggle && bAttackerLiving && !bAttackerAlreadyDisabled;
}

int32 FBattleAbilityRules::GetAftermathDamage(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bContactKnockout,
	const bool bDampActive, const int32 AttackerMaximumHP)
{
	return AbilityId == GetAftermathId() && !bSuppressed && bContactKnockout && !bDampActive
			&& AttackerMaximumHP > 0
		? FMath::Max(1, AttackerMaximumHP / 4)
		: 0;
}

bool FBattleAbilityRules::ShouldLiquidOozeReverseDrain(
	const FAbilityId& AbilityId, const bool bSuppressed)
{
	return AbilityId == GetLiquidOozeId() && !bSuppressed;
}

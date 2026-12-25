#include "Battle/BattleAbility.h"
#include "Battle/BattleDirectDamage.h"

// Pure Gen VII rules for abilities that read the opponents' moves on entry:
// Forewarn and Anticipation. Frisk needs no rule beyond its hook.

int32 FBattleAbilityRules::GetForewarnMovePower(const FBattleMoveDefinition& Move)
{
	if (Move.Category != EBattleMoveCategory::Physical
		&& Move.Category != EBattleMoveCategory::Special)
	{
		return 0;
	}
	if (FBattleDirectDamageRules::GetMoveKind(Move) == EBattleDirectDamageKind::OneHitKnockOut)
	{
		return 150;
	}
	// Moves without a fixed base power (level damage, variable power) count as 80.
	return Move.Power > 1 ? Move.Power : 80;
}

FDefinitionId FBattleAbilityRules::GetForewarnRulePurpose()
{
	FDefinitionId Purpose;
	const bool bCreated = FDefinitionId::TryCreate(
		FName(TEXT("Rule.Ability.Forewarn")), Purpose);
	check(bCreated);
	return Purpose;
}

bool FBattleAbilityRules::IsAnticipationThreat(
	const FBattleMoveDefinition& Move, const FBattleTypeEffectiveness& Effectiveness)
{
	if (Move.Category != EBattleMoveCategory::Physical
		&& Move.Category != EBattleMoveCategory::Special)
	{
		return false;
	}
	return Effectiveness.Numerator > Effectiveness.Denominator
		|| FBattleDirectDamageRules::GetMoveKind(Move) == EBattleDirectDamageKind::OneHitKnockOut;
}

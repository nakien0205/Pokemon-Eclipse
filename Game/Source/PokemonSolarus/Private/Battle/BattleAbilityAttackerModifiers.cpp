#include "Battle/BattleAbility.h"

namespace BattleAbilityAttackerModifiersPrivate
{
	constexpr int32 OneAndAHalfQ12 = 6144;
	constexpr int32 OnePointThreeQ12 = 5325;
	constexpr int32 OnePointTwoQ12 = 4915;

	bool IsSandForceType(const EPokemonType Type)
	{
		return Type == EPokemonType::Rock || Type == EPokemonType::Ground
			|| Type == EPokemonType::Steel;
	}
}

void FBattleAbilityRules::EvaluateAttackerAbilityModifier(
	const FBattleAttackerAbilityModifierFacts& Facts,
	FBattleAttackerAbilityModifierResult& OutResult)
{
	using namespace BattleAbilityAttackerModifiersPrivate;
	OutResult = FBattleAttackerAbilityModifierResult();
	if (Facts.bSuppressed)
	{
		return;
	}
	switch (GetKind(Facts.AbilityId))
	{
	case EBattleAbilityKind::Hustle:
		OutResult.HookPoint = EBattleAbilityItemHookPoint::OffensiveStat;
		OutResult.bApplies = Facts.MoveCategory == EBattleMoveCategory::Physical;
		OutResult.ModifierQ12 = OneAndAHalfQ12;
		break;
	case EBattleAbilityKind::SolarPower:
		OutResult.HookPoint = EBattleAbilityItemHookPoint::OffensiveStat;
		OutResult.bApplies = Facts.MoveCategory == EBattleMoveCategory::Special
			&& Facts.bSunEffective;
		OutResult.ModifierQ12 = OneAndAHalfQ12;
		break;
	case EBattleAbilityKind::SheerForce:
		OutResult.HookPoint = EBattleAbilityItemHookPoint::Power;
		OutResult.bApplies = Facts.bMoveHasSecondaryEffects;
		OutResult.ModifierQ12 = OnePointThreeQ12;
		break;
	case EBattleAbilityKind::SandForce:
		OutResult.HookPoint = EBattleAbilityItemHookPoint::Power;
		OutResult.bApplies = Facts.bSandstormEffective && IsSandForceType(Facts.MoveType);
		OutResult.ModifierQ12 = OnePointThreeQ12;
		break;
	case EBattleAbilityKind::Analytic:
		OutResult.HookPoint = EBattleAbilityItemHookPoint::Power;
		OutResult.bApplies = Facts.bMovesLast;
		OutResult.ModifierQ12 = OnePointThreeQ12;
		break;
	case EBattleAbilityKind::IronFist:
		OutResult.HookPoint = EBattleAbilityItemHookPoint::Power;
		OutResult.bApplies = Facts.bPunchMove;
		OutResult.ModifierQ12 = OnePointTwoQ12;
		break;
	default:
		return;
	}
	if (!OutResult.bApplies)
	{
		OutResult.ModifierQ12 = 4096;
	}
}

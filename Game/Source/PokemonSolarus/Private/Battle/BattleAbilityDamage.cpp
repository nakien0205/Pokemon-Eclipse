#include "Battle/BattleAbility.h"

#include "Battle/BattleMajorStatus.h"

namespace BattleAbilityDamagePrivate
{
	bool IsDamagingCategory(const EBattleMoveCategory Category)
	{
		return Category == EBattleMoveCategory::Physical
			|| Category == EBattleMoveCategory::Special;
	}

	bool IsKnownEffectiveness(const FBattleTypeEffectiveness& Effectiveness)
	{
		return (Effectiveness.Numerator == 0 && Effectiveness.Denominator == 1)
			|| (Effectiveness.Numerator == 1 && Effectiveness.Denominator == 4)
			|| (Effectiveness.Numerator == 1 && Effectiveness.Denominator == 2)
			|| (Effectiveness.Numerator == 1 && Effectiveness.Denominator == 1)
			|| (Effectiveness.Numerator == 2 && Effectiveness.Denominator == 1)
			|| (Effectiveness.Numerator == 4 && Effectiveness.Denominator == 1);
	}
}

bool FBattleAbilityRules::TryEvaluateDamageModifier(
	const FBattleAbilityDamageFacts& Facts,
	FBattleAbilityDamageResult& OutResult)
{
	OutResult = FBattleAbilityDamageResult();
	const EBattleAbilityKind Kind = GetKind(Facts.AbilityId);
	if (Kind != EBattleAbilityKind::Adaptability
		&& Kind != EBattleAbilityKind::TintedLens
		&& Kind != EBattleAbilityKind::Technician
		&& Kind != EBattleAbilityKind::Guts
		&& Kind != EBattleAbilityKind::ThickFat
		&& Kind != EBattleAbilityKind::Filter
		&& Kind != EBattleAbilityKind::Reckless
		&& Kind != EBattleAbilityKind::RockHead)
	{
		return false;
	}
	const bool bValidMoveType = Facts.bBuiltInStruggle
		? Facts.bTypelessDamage && Facts.MoveType == EPokemonType::Invalid
			&& Facts.MoveCategory == EBattleMoveCategory::Physical
			&& Facts.TypeEffectiveness.Numerator == 1
			&& Facts.TypeEffectiveness.Denominator == 1
			&& !Facts.bMatchingUserType
		: !Facts.bTypelessDamage && FBattleTypeChart::IsKnownType(Facts.MoveType);
	if (!BattleAbilityDamagePrivate::IsDamagingCategory(Facts.MoveCategory)
		|| !bValidMoveType
		|| !BattleAbilityDamagePrivate::IsKnownEffectiveness(Facts.TypeEffectiveness)
		|| (Facts.MajorStatusId.IsValid()
			&& !FBattleMajorStatusRules::IsCanonical(Facts.MajorStatusId))
		|| (Kind == EBattleAbilityKind::Technician && Facts.EffectivePower <= 0))
	{
		return false;
	}

	OutResult.bValid = true;
	OutResult.Outcome = EBattleAbilityItemActivationOutcome::Ineligible;
	if (Facts.bSuppressed || Facts.bIgnored)
	{
		OutResult.Outcome = Facts.bSuppressed
			? EBattleAbilityItemActivationOutcome::Suppressed
			: EBattleAbilityItemActivationOutcome::Ignored;
		return true;
	}

	switch (Kind)
	{
	case EBattleAbilityKind::Adaptability:
		OutResult.bApplies = !Facts.bTypelessDamage && Facts.bMatchingUserType;
		OutResult.ModifierQ12 = OutResult.bApplies ? 8192 : 4096;
		break;
	case EBattleAbilityKind::TintedLens:
		OutResult.bApplies = !Facts.bTypelessDamage
			&& Facts.TypeEffectiveness.Numerator > 0
			&& Facts.TypeEffectiveness.Numerator < Facts.TypeEffectiveness.Denominator;
		OutResult.ModifierQ12 = OutResult.bApplies ? 8192 : 4096;
		break;
	case EBattleAbilityKind::Technician:
		OutResult.bApplies = Facts.EffectivePower <= 60;
		OutResult.ModifierQ12 = OutResult.bApplies ? 6144 : 4096;
		break;
	case EBattleAbilityKind::Guts:
		OutResult.bApplies = Facts.MoveCategory == EBattleMoveCategory::Physical
			&& Facts.MajorStatusId.IsValid();
		OutResult.ModifierQ12 = OutResult.bApplies ? 6144 : 4096;
		OutResult.bBypassBurnPenalty = OutResult.bApplies;
		break;
	case EBattleAbilityKind::ThickFat:
		OutResult.bApplies = Facts.MoveType == EPokemonType::Fire
			|| Facts.MoveType == EPokemonType::Ice;
		OutResult.ModifierQ12 = OutResult.bApplies ? 2048 : 4096;
		break;
	case EBattleAbilityKind::Filter:
		OutResult.bApplies = !Facts.bTypelessDamage
			&& Facts.TypeEffectiveness.Numerator > Facts.TypeEffectiveness.Denominator;
		OutResult.ModifierQ12 = OutResult.bApplies ? 3072 : 4096;
		break;
	case EBattleAbilityKind::Reckless:
		OutResult.bApplies = Facts.bAuthoredRecoil && !Facts.bBuiltInStruggle;
		OutResult.ModifierQ12 = OutResult.bApplies ? 4915 : 4096;
		break;
	case EBattleAbilityKind::RockHead:
		OutResult.bApplies = Facts.bAuthoredRecoil && !Facts.bBuiltInStruggle;
		break;
	default:
		return false;
	}
	if (OutResult.bApplies)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::Applied;
	}
	return true;
}

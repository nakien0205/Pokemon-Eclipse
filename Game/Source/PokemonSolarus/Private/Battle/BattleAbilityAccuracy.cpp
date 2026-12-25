#include "Battle/BattleAbility.h"

bool FBattleAbilityRules::TryGetAccuracyModifier(
	const FBattleAbilityAccuracyFacts& Facts,
	FBattleAbilityAccuracyResult& OutResult)
{
	OutResult = FBattleAbilityAccuracyResult();
	switch (GetKind(Facts.AbilityId))
	{
	case EBattleAbilityKind::CompoundEyes:
		OutResult.bValid = true;
		if (!Facts.bSuppressed) OutResult.ModifierQ12 = 5325;
		return true;
	case EBattleAbilityKind::Hustle:
		OutResult.bValid = true;
		if (!Facts.bSuppressed && Facts.MoveCategory == EBattleMoveCategory::Physical)
		{
			OutResult.ModifierQ12 = 3277;
		}
		return true;
	case EBattleAbilityKind::KeenEye:
		OutResult.bValid = true;
		OutResult.bIgnoreTargetEvasion = !Facts.bSuppressed;
		return true;
	case EBattleAbilityKind::TangledFeet:
		OutResult.bValid = true;
		if (!Facts.bSuppressed && !Facts.bIgnored && Facts.bConfused)
		{
			OutResult.ModifierQ12 = 2048;
		}
		return true;
	case EBattleAbilityKind::SandVeil:
		OutResult.bValid = true;
		if (!Facts.bSuppressed && !Facts.bIgnored && Facts.bSandstormEffective)
		{
			OutResult.ModifierQ12 = 3277;
		}
		return true;
	case EBattleAbilityKind::SnowCloak:
		OutResult.bValid = true;
		if (!Facts.bSuppressed && !Facts.bIgnored && Facts.bHailOrSnowEffective)
		{
			OutResult.ModifierQ12 = 3277;
		}
		return true;
	default:
		return false;
	}
}

bool FBattleAbilityRules::ShouldKeenEyePreventDrop(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bIgnored, const bool bOpponentSource,
	const int32 AccuracyStageDelta)
{
	return AbilityId == GetKeenEyeId() && !bSuppressed && !bIgnored
		&& bOpponentSource && AccuracyStageDelta < 0;
}

bool FBattleAbilityRules::ShouldSandVeilPreventResidual(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bSandstormEffective)
{
	return AbilityId == GetSandVeilId() && !bSuppressed && bSandstormEffective;
}

bool FBattleAbilityRules::ShouldWonderSkinLowerAccuracy(
	const FAbilityId& AbilityId, const bool bSuppressed,
	const bool bIgnored, const bool bStatusMove)
{
	return AbilityId == GetWonderSkinId() && !bSuppressed && !bIgnored && bStatusMove;
}

bool FBattleAbilityRules::ShouldNoGuardGuaranteeHit(
	const FAbilityId& UserAbilityId, const bool bUserSuppressed,
	const FAbilityId& TargetAbilityId, const bool bTargetSuppressed)
{
	return (UserAbilityId == GetNoGuardId() && !bUserSuppressed)
		|| (TargetAbilityId == GetNoGuardId() && !bTargetSuppressed);
}

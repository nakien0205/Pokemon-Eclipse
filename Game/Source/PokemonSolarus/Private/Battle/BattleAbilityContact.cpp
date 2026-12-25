#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"

bool FBattleAbilityRules::ShouldStaticDraw(
	const FBattleAbilityContactFacts& Facts)
{
	return Facts.AbilityId == GetStaticId() && Facts.bReachedHolder
		&& Facts.bDamagingContact && !Facts.bSuppressed;
}

bool FBattleAbilityRules::ShouldPoisonPointDraw(
	const FBattleAbilityContactFacts& Facts)
{
	return Facts.AbilityId == GetPoisonPointId() && Facts.bReachedHolder
		&& Facts.bDamagingContact && !Facts.bSuppressed;
}

bool FBattleAbilityRules::ShouldFlameBodyDraw(
	const FBattleAbilityContactFacts& Facts)
{
	return Facts.AbilityId == GetFlameBodyId() && Facts.bReachedHolder
		&& Facts.bDamagingContact && !Facts.bSuppressed;
}

bool FBattleAbilityRules::ShouldPoisonTouchDraw(
	const FBattleAbilityContactFacts& Facts,
	const bool bTargetLiving, const bool bTargetShieldDust)
{
	return Facts.AbilityId == GetPoisonTouchId() && Facts.bReachedHolder
		&& Facts.bDamagingContact && !Facts.bSuppressed
		&& bTargetLiving && !bTargetShieldDust;
}

bool FBattleAbilityRules::ShouldEffectSporeDraw(
	const FBattleAbilityContactFacts& Facts, const bool bAttackerGrassType)
{
	return Facts.AbilityId == GetEffectSporeId() && Facts.bReachedHolder
		&& Facts.bDamagingContact && !Facts.bSuppressed && !bAttackerGrassType;
}

bool FBattleAbilityRules::TryGetEffectSporeStatus(
	const int32 Roll, FConditionId& OutStatusId)
{
	OutStatusId = FConditionId();
	if (Roll < 0 || Roll > 99)
	{
		return false;
	}
	if (Roll <= 10)
	{
		OutStatusId = FBattleMajorStatusRules::GetSleepId();
	}
	else if (Roll <= 20)
	{
		OutStatusId = FBattleMajorStatusRules::GetParalysisId();
	}
	else if (Roll <= 29)
	{
		OutStatusId = FBattleMajorStatusRules::GetPoisonId();
	}
	return true;
}

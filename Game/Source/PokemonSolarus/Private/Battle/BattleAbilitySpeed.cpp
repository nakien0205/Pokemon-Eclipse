#include "Battle/BattleAbility.h"
#include "Math/NumericLimits.h"

bool FBattleAbilityRules::TryApplyChlorophyllSpeed(
	const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed)
{
	OutSpeed = Facts.CurrentSpeed;
	if (Facts.AbilityId != GetChlorophyllId() || Facts.CurrentSpeed <= 0)
	{
		return false;
	}
	if (!Facts.bSuppressed && Facts.bSunEffective)
	{
		if (Facts.CurrentSpeed > TNumericLimits<int32>::Max() / 2)
		{
			return false;
		}
		OutSpeed = Facts.CurrentSpeed * 2;
	}
	return true;
}

bool FBattleAbilityRules::TryApplySwiftSwimSpeed(
	const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed)
{
	OutSpeed = Facts.CurrentSpeed;
	if (Facts.AbilityId != GetSwiftSwimId() || Facts.CurrentSpeed <= 0)
	{
		return false;
	}
	if (!Facts.bSuppressed && Facts.bRainEffective)
	{
		if (Facts.CurrentSpeed > TNumericLimits<int32>::Max() / 2)
		{
			return false;
		}
		OutSpeed = Facts.CurrentSpeed * 2;
	}
	return true;
}

bool FBattleAbilityRules::TryApplySandRushSpeed(
	const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed)
{
	OutSpeed = Facts.CurrentSpeed;
	if (Facts.AbilityId != GetSandRushId() || Facts.CurrentSpeed <= 0)
	{
		return false;
	}
	if (!Facts.bSuppressed && Facts.bSandstormEffective)
	{
		if (Facts.CurrentSpeed > TNumericLimits<int32>::Max() / 2)
		{
			return false;
		}
		OutSpeed = Facts.CurrentSpeed * 2;
	}
	return true;
}

bool FBattleAbilityRules::TryApplyQuickFeetSpeed(
	const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed)
{
	OutSpeed = Facts.CurrentSpeed;
	if (Facts.AbilityId != GetQuickFeetId() || Facts.CurrentSpeed <= 0)
	{
		return false;
	}
	if (!Facts.bSuppressed && Facts.bHasMajorStatus)
	{
		if (Facts.CurrentSpeed > TNumericLimits<int32>::Max() / 3)
		{
			return false;
		}
		OutSpeed = Facts.CurrentSpeed * 3 / 2;
	}
	return true;
}

bool FBattleAbilityRules::TryApplyUnburdenSpeed(
	const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed)
{
	OutSpeed = Facts.CurrentSpeed;
	if (Facts.AbilityId != GetUnburdenId() || Facts.CurrentSpeed <= 0)
	{
		return false;
	}
	if (!Facts.bSuppressed && Facts.bHeldItemLost)
	{
		if (Facts.CurrentSpeed > TNumericLimits<int32>::Max() / 2)
		{
			return false;
		}
		OutSpeed = Facts.CurrentSpeed * 2;
	}
	return true;
}

bool FBattleAbilityRules::ShouldQuickFeetIgnoreParalysisSpeedDrop(
	const FAbilityId& AbilityId, const bool bSuppressed)
{
	return AbilityId == GetQuickFeetId() && !bSuppressed;
}

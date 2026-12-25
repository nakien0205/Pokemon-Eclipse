#include "BattleCrashDamage.h"

bool BattleCrashDamage::IsCrashEffect(const FBattleMoveEffectDescriptor& Effect)
{
	return EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::OnMoveFailure);
}

const FBattleMoveEffectDescriptor* BattleCrashDamage::FindCrashEffect(const FBattleMoveDefinition& Move)
{
	return Move.Effects.FindByPredicate(
		[](const FBattleMoveEffectDescriptor& Effect) { return IsCrashEffect(Effect); });
}

int32 BattleCrashDamage::GetDamage(const FBattleMoveEffectDescriptor& Effect, const int32 MaximumHP)
{
	return FMath::Max(1, static_cast<int32>(
		static_cast<int64>(MaximumHP) * Effect.MagnitudeNumerator / Effect.MagnitudeDenominator));
}

bool BattleCrashDamage::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	bool bAfterDamage = false;
	int32 CrashCount = 0;
	for (const FBattleMoveEffectDescriptor& Effect : Move.Effects)
	{
		bAfterDamage |= Effect.Kind == EBattleMoveEffectKind::Damage;
		if (!IsCrashEffect(Effect))
		{
			continue;
		}
		if (++CrashCount > 1
			|| !bAfterDamage
			|| Effect.Kind != EBattleMoveEffectKind::Recoil
			|| Effect.Target != EBattleEffectTarget::User
			|| Effect.Flags != EBattleMoveEffectFlags::OnMoveFailure
			|| Effect.ChanceNumerator != 1 || Effect.ChanceDenominator != 1
			|| Effect.MagnitudeNumerator < 1
			|| Effect.MagnitudeDenominator <= Effect.MagnitudeNumerator)
		{
			return false;
		}
	}
	return true;
}

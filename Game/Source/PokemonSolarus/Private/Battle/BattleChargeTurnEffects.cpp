#include "BattleChargeTurnEffects.h"

bool BattleChargeTurnEffects::IsChargeTurnEffect(const FBattleMoveEffectDescriptor& Effect)
{
	return EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::OnChargeTurn);
}

bool BattleChargeTurnEffects::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	bool bAfterCharge = false;
	bool bAfterDamage = false;
	for (const FBattleMoveEffectDescriptor& Effect : Move.Effects)
	{
		bAfterCharge |= Effect.Kind == EBattleMoveEffectKind::Charge;
		bAfterDamage |= Effect.Kind == EBattleMoveEffectKind::Damage;
		if (IsChargeTurnEffect(Effect)
			&& (!bAfterCharge || bAfterDamage
				|| Effect.Kind != EBattleMoveEffectKind::ModifyStatStage
				|| Effect.Target != EBattleEffectTarget::User
				|| Effect.Flags != EBattleMoveEffectFlags::OnChargeTurn
				|| Effect.ChanceNumerator != 1 || Effect.ChanceDenominator != 1
				// A move that may release at once has no charging turn to run it on.
				|| EnumHasAnyFlags(Move.Flags, EBattleMoveFlags::SkipsChargeInSun)))
		{
			return false;
		}
	}
	return true;
}

#include "BattleAddedEffectValidation.h"

bool BattleAddedEffectValidation::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	bool bAfterDamage = false;
	for (const FBattleMoveEffectDescriptor& Effect : Move.Effects)
	{
		bAfterDamage |= Effect.Kind == EBattleMoveEffectKind::Damage;
		if (Effect.Kind == EBattleMoveEffectKind::NoEffect
			|| Effect.Kind == EBattleMoveEffectKind::EndWildBattle)
		{
			if (Move.Effects.Num() != 1
				|| Move.Category != EBattleMoveCategory::Status
				|| Move.TargetClass != EBattleTargetClass::Self
				|| Effect.Target != EBattleEffectTarget::User
				|| Effect.Flags != EBattleMoveEffectFlags::None
				|| Effect.ChanceNumerator != 1 || Effect.ChanceDenominator != 1)
			{
				return false;
			}
			continue;
		}
		const bool bRandomStatus = Effect.Kind == EBattleMoveEffectKind::RandomMajorStatus;
		const bool bSplash = Effect.Kind == EBattleMoveEffectKind::SplashTargetAllies;
		const bool bTypeLoss = Effect.Kind == EBattleMoveEffectKind::UserLosesMoveType;
		const bool bGround = Effect.Kind == EBattleMoveEffectKind::GroundTarget;
		if (!bRandomStatus && !bSplash && !bTypeLoss && !bGround)
		{
			continue;
		}
		if (!bAfterDamage
			|| Effect.Target != (bTypeLoss
				? EBattleEffectTarget::User : EBattleEffectTarget::ResolvedTarget)
			|| Effect.Flags != EBattleMoveEffectFlags::None
			|| (bRandomStatus && Effect.ChanceDenominator != 100)
			|| (!bRandomStatus && (Effect.ChanceNumerator != 1 || Effect.ChanceDenominator != 1))
			|| (bTypeLoss && Move.Type != EPokemonType::Fire)  // The marker only stands for Fire.
			|| (bSplash
				&& (Move.TargetClass != EBattleTargetClass::SelectedOpponent
					|| Effect.MagnitudeNumerator < 1
					|| Effect.MagnitudeDenominator <= Effect.MagnitudeNumerator)))
		{
			return false;
		}
	}
	return true;
}

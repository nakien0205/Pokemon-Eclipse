#include "BattleStatStageMoveValidation.h"

namespace BattleStatStageMoveValidationPrivate
{
	bool IsKnownBattleStat(const EBattleStat Value)
	{
		return static_cast<uint8>(Value) <= static_cast<uint8>(EBattleStat::Evasion);
	}

	bool IsPrimaryChance(const FBattleMoveEffectDescriptor& Effect)
	{
		return Effect.ChanceNumerator == 1 && Effect.ChanceDenominator == 1;
	}

	bool IsTargetTransferKind(const EBattleMoveEffectKind Kind)
	{
		return Kind == EBattleMoveEffectKind::CopyStatStages
			|| Kind == EBattleMoveEffectKind::SwapOffensiveStatStages
			|| Kind == EBattleMoveEffectKind::SwapDefensiveStatStages;
	}

	bool IsStockpileKind(const EBattleMoveEffectKind Kind)
	{
		return Kind == EBattleMoveEffectKind::Stockpile
			|| Kind == EBattleMoveEffectKind::StockpileHeal;
	}

	bool IsBatch26EffectKind(const EBattleMoveEffectKind Kind)
	{
		return IsTargetTransferKind(Kind)
			|| Kind == EBattleMoveEffectKind::SetStatStageWithHPCost
			|| Kind == EBattleMoveEffectKind::ModifyRandomStatStage
			|| Kind == EBattleMoveEffectKind::BoostGroundedGrassTypes
			|| IsStockpileKind(Kind);
	}

	bool IsEffectShapeValid(
		const FBattleMoveDefinition& Move,
		const FBattleMoveEffectDescriptor& Effect)
	{
		if (EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::RequiresPoisonedTarget))
		{
			if (Effect.Kind != EBattleMoveEffectKind::ModifyStatStage
				|| Move.Category != EBattleMoveCategory::Status
				|| !IsPrimaryChance(Effect)
				|| (Effect.Target != EBattleEffectTarget::ResolvedTarget
					&& Effect.Target != EBattleEffectTarget::AllResolvedTargets)
				|| Effect.Flags != EBattleMoveEffectFlags::RequiresPoisonedTarget)
			{
				return false;
			}
		}

		if (!IsBatch26EffectKind(Effect.Kind))
		{
			return true;
		}

		if (Move.Effects.Num() != 1
			|| Move.Category != EBattleMoveCategory::Status
			|| !IsPrimaryChance(Effect)
			|| Effect.Flags != EBattleMoveEffectFlags::None)
		{
			return false;
		}

		if (IsTargetTransferKind(Effect.Kind))
		{
			return !IsKnownBattleStat(Effect.Stat)
				&& (Move.TargetClass == EBattleTargetClass::SelectedOpponent
					|| Move.TargetClass == EBattleTargetClass::SelectedOtherBattler)
				&& Effect.Target == EBattleEffectTarget::ResolvedTarget;
		}

		if (Effect.Kind == EBattleMoveEffectKind::SetStatStageWithHPCost)
		{
			return Move.TargetClass == EBattleTargetClass::Self
				&& Effect.Target == EBattleEffectTarget::User
				&& IsKnownBattleStat(Effect.Stat)
				&& Effect.MagnitudeNumerator >= 1
				&& Effect.MagnitudeNumerator < Effect.MagnitudeDenominator;
		}

		if (Effect.Kind == EBattleMoveEffectKind::ModifyRandomStatStage)
		{
			return Move.TargetClass == EBattleTargetClass::Self
				&& Effect.Target == EBattleEffectTarget::User
				&& !IsKnownBattleStat(Effect.Stat)
				&& Effect.MagnitudeNumerator > 0
				&& Effect.MagnitudeDenominator == 1;
		}

		if (Effect.Kind == EBattleMoveEffectKind::BoostGroundedGrassTypes)
		{
			return Move.TargetClass == EBattleTargetClass::Field
				&& Effect.Target == EBattleEffectTarget::Field
				&& !IsKnownBattleStat(Effect.Stat)
				&& Effect.MagnitudeNumerator > 0
				&& Effect.MagnitudeDenominator == 1;
		}

		if (IsStockpileKind(Effect.Kind))
		{
			return Move.TargetClass == EBattleTargetClass::Self
				&& Effect.Target == EBattleEffectTarget::User
				&& !IsKnownBattleStat(Effect.Stat);
		}

		return false;
	}
}

bool BattleStatStageMoveValidation::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	if (Move.PowerRule == EBattleMovePowerRule::StockpileLayers
		&& Move.UseRule != EBattleMoveUseRule::HasStockpile)
	{
		return false;
	}

	for (const FBattleMoveEffectDescriptor& Effect : Move.Effects)
	{
		if (!BattleStatStageMoveValidationPrivate::IsEffectShapeValid(Move, Effect))
		{
			return false;
		}
	}
	return true;
}

bool BattleStatStageMoveValidation::RequiresStockpileCondition(const FBattleMoveDefinition& Move)
{
	if (Move.PowerRule == EBattleMovePowerRule::StockpileLayers
		|| Move.UseRule == EBattleMoveUseRule::HasStockpile)
	{
		return true;
	}
	for (const FBattleMoveEffectDescriptor& Effect : Move.Effects)
	{
		if (BattleStatStageMoveValidationPrivate::IsStockpileKind(Effect.Kind))
		{
			return true;
		}
	}
	return false;
}

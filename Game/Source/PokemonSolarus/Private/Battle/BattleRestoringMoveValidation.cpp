#include "BattleRestoringMoveValidation.h"

namespace BattleRestoringMoveValidationPrivate
{
	bool IsPrimary(const FBattleMoveEffectDescriptor& Effect)
	{
		return Effect.ChanceNumerator == 1 && Effect.ChanceDenominator == 1;
	}

	bool IsRestoringKind(const EBattleMoveEffectKind Kind)
	{
		return Kind == EBattleMoveEffectKind::RestSleep
			|| Kind == EBattleMoveEffectKind::CureMajorStatus
			|| Kind == EBattleMoveEffectKind::ResetStatStages;
	}

	/** Clear Smog: a damaging move that also returns its target's stages to 0. */
	bool IsTargetReset(const FBattleMoveDefinition& Move, const FBattleMoveEffectDescriptor& Effect)
	{
		return Effect.Kind == EBattleMoveEffectKind::ResetStatStages
			&& Move.Category != EBattleMoveCategory::Status
			&& Move.TargetClass == EBattleTargetClass::SelectedOpponent
			&& Effect.Target == EBattleEffectTarget::ResolvedTarget;
	}

	bool IsTargetValid(const FBattleMoveDefinition& Move, const FBattleMoveEffectDescriptor& Effect)
	{
		const bool bUser = Move.TargetClass == EBattleTargetClass::Self
			&& Effect.Target == EBattleEffectTarget::User;
		switch (Effect.Kind)
		{
		case EBattleMoveEffectKind::RestSleep:
			return bUser;
		case EBattleMoveEffectKind::CureMajorStatus:
			return bUser || (Move.TargetClass == EBattleTargetClass::UserSide
				&& Effect.Target == EBattleEffectTarget::UserSide);
		case EBattleMoveEffectKind::ResetStatStages:
			return IsTargetReset(Move, Effect)
				|| (Move.TargetClass == EBattleTargetClass::Field
					&& Effect.Target == EBattleEffectTarget::Field);
		default:
			return true;
		}
	}
}

bool FBattleRestoringMoveValidation::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	using namespace BattleRestoringMoveValidationPrivate;
	constexpr EBattleMoveEffectFlags RestoringFlags =
		EBattleMoveEffectFlags::RequiresPreviousEffect
		| EBattleMoveEffectFlags::ScalesWithWeather
		| EBattleMoveEffectFlags::DoubledInSun;
	for (int32 Index = 0; Index < Move.Effects.Num(); ++Index)
	{
		const FBattleMoveEffectDescriptor& Effect = Move.Effects[Index];
		const bool bFlagged = EnumHasAnyFlags(Effect.Flags, RestoringFlags);
		if (!bFlagged && !IsRestoringKind(Effect.Kind))
		{
			continue;
		}
		if ((Move.Category != EBattleMoveCategory::Status && !IsTargetReset(Move, Effect))
			|| !IsPrimary(Effect)
			|| !IsTargetValid(Move, Effect)
			|| (bFlagged && Effect.Target != EBattleEffectTarget::User))
		{
			return false;
		}
		if (EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::RequiresPreviousEffect)
			&& (Index == 0 || Move.Effects[Index - 1].Target != EBattleEffectTarget::User))
		{
			return false;
		}
		if (EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::ScalesWithWeather)
			&& (Effect.Kind != EBattleMoveEffectKind::Heal
				|| Effect.MagnitudeNumerator != 1 || Effect.MagnitudeDenominator != 2))
		{
			return false;
		}
		if (EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::DoubledInSun)
			&& (Effect.Kind != EBattleMoveEffectKind::ModifyStatStage
				|| Effect.MagnitudeNumerator <= 0))
		{
			return false;
		}
	}
	return true;
}

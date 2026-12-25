#include "BattleMoveSharedChance.h"

namespace BattleMoveSharedChancePrivate
{
	bool IsSelfStatSecondary(const FBattleMoveEffectDescriptor& Effect)
	{
		return Effect.Kind == EBattleMoveEffectKind::ModifyStatStage
			&& Effect.Target == EBattleEffectTarget::User
			&& Effect.ChanceDenominator == 100
			&& !EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::PerHit);
	}
}

bool BattleMoveSharedChance::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	using namespace BattleMoveSharedChancePrivate;
	for (int32 Index = 0; Index < Move.Effects.Num(); ++Index)
	{
		const FBattleMoveEffectDescriptor& Effect = Move.Effects[Index];
		if (!EnumHasAnyFlags(Effect.Flags, EBattleMoveEffectFlags::SharesPreviousChance))
		{
			continue;
		}
		if (Index == 0
			|| !IsSelfStatSecondary(Effect)
			|| !IsSelfStatSecondary(Move.Effects[Index - 1])
			|| Move.Effects[Index - 1].ChanceNumerator != Effect.ChanceNumerator)
		{
			return false;
		}
	}
	return true;
}

#include "BattleOpponentMoveUsability.h"

#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleSnapshot.h"
#include "BattleDamageRuleFlags.h"
#include "BattleEffectiveTypes.h"
#include "BattleTypeLoss.h"

bool BattleOpponentMoveUsability::IsUselessAgainst(
	const FBattleMoveDefinition& Move,
	const FBattleEffectiveTypes& UserTypes,
	const FBattleObservedBattler& Target,
	const FBattleEffectiveTypes& TargetTypes)
{
	const bool bTargetIsAwake = Target.MajorStatusId != FBattleMajorStatusRules::GetSleepId();
	return !BattleTypeLoss::CanUse(Move, UserTypes)
		|| (bTargetIsAwake && BattleDamageRuleFlags::HasDamageFlag(
				Move, EBattleMoveEffectFlags::RequiresSleepingTarget))
		|| (TargetTypes.Has(Move.Type) && BattleDamageRuleFlags::HasDamageFlag(
				Move, EBattleMoveEffectFlags::OneHitKnockOutFavorsOwnType))
		|| (!UserTypes.SharesAnyTypeWith(TargetTypes) && BattleDamageRuleFlags::HasDamageFlag(
				Move, EBattleMoveEffectFlags::RequiresSharedTypeWithUser));
}

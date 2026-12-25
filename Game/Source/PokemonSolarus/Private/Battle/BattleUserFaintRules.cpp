#include "BattleUserFaintRules.h"

bool BattleUserFaintRules::AreFlagsValid(const FBattleMoveDefinition& Move)
{
	return !EnumHasAnyFlags(Move.Flags, EBattleMoveFlags::UserFaintsOnHit)
		|| (Move.TargetClass == EBattleTargetClass::SelectedOpponent
			&& !EnumHasAnyFlags(
				Move.Flags, EBattleMoveFlags::UserFaintsOnUse | EBattleMoveFlags::RampageLock));
}

#include "BattleIngrain.h"

#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

bool BattleIngrain::IsRooted(const FBattleBattlerState& Battler)
{
	return Battler.Volatiles.ContainsByPredicate(
		[](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == FBattleVolatileRules::GetIngrainId();
		});
}

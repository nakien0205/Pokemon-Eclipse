#pragma once

#include "BattleState.h"

struct FBattleStatusAbilityCurePlan
{
	FConditionId StatusId;
	FAbilityId AbilityId;
	bool bApplies = false;
};

namespace BattleStatusAbilityCure
{
	bool TryPrepare(
		const FBattleBattlerState& Battler,
		FBattleStatusAbilityCurePlan& OutPlan);
}

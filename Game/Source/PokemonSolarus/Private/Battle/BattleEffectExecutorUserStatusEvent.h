#pragma once

#include "BattleEffectExecutorContext.h"

namespace BattleEffectExecutorPrivate
{
	/** Reports that a condition of the move's user started (0 to 1) or ended (1 to 0). */
	[[nodiscard]] bool TryAppendUserStatusEvent(
		FStateExecutionContext& Context,
		FBattleEffectExecutionResult& Result,
		const FBattleResolvedTarget& User,
		const FConditionId& ConditionId,
		int64 Before,
		int64 After);
}

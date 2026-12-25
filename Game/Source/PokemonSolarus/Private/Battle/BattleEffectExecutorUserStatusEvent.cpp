#include "BattleEffectExecutorUserStatusEvent.h"

namespace BattleEffectExecutorPrivate
{
	bool TryAppendUserStatusEvent(
		FStateExecutionContext& Context,
		FBattleEffectExecutionResult& Result,
		const FBattleResolvedTarget& User,
		const FConditionId& ConditionId,
		const int64 Before,
		const int64 After)
	{
		FBattleEventTarget EventTarget;
		if (!Context.TryBuildEventTarget(User, EventTarget))
		{
			return false;
		}
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::StatusChanged;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(MoveTemp(EventTarget));
		Event.NumericBefore = Before;
		Event.NumericAfter = After;
		Event.NumericDelta = After - Before;
		Event.AffectedConditionId = ConditionId;
		return true;
	}
}

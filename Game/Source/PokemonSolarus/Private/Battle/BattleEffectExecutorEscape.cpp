#include "BattleEffectExecutorContext.h"

#include "Battle/BattleState.h"
#include "BattleEngineMoveEscape.h"

// Teleport: reports the escape and its cause; the move checkpoint then ends the battle.

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::ApplyEndWildBattle(
		const FBattleResolvedTarget& Target)
	{
		const TOptional<EBattleOutcomeCause> Cause =
			BattleEngineMoveEscape::FindCause(State, Request.UserBattlerId);
		if (!Cause.IsSet())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr || !TryBuildEventTarget(Target, EventTarget))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::Escaped;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(MoveTemp(EventTarget));
		ExecutionResult->EscapeCause = Cause;

		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}
}

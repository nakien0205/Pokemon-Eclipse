#include "BattleEffectExecutorUserStatusEvent.h"

#include "BattleState.h"
#include "Battle/BattleTargeting.h"
#include "BattleRollout.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyPostMoveRollout(
		FBattleEffectExecutionResult& Result,
		EBattleEffectExecutorError& OutError)
	{
		if (Request.Move->PowerRule != EBattleMovePowerRule::RolloutHits)
		{
			return true;
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		FBattleBattlerTarget UserTarget;
		UserTarget.ActiveSlotId = Request.UserSlotId;
		UserTarget.BattlerId = Request.UserBattlerId;
		FBattleResolvedTarget ResolvedUser;
		if (User == nullptr || !FBattleResolvedTarget::TryCreateBattler(UserTarget, ResolvedUser))
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}
		if (User->CurrentHP <= 0 || User->bFainted || User->bCaptured || User->bRemoved)
		{
			return true;
		}

		const FConditionId RolloutId = FBattleRolloutRules::GetConditionId();
		FBattleConditionState* Lock = FindMutableVolatile(*User, RolloutId);
		const bool bWasLocked = Lock != nullptr;
		// The move connected when its damage reached another battler (or its Substitute).
		const FBattleRolloutUseResult Use = FBattleRolloutRules::ResolveUse(
			bWasLocked ? Lock->RemainingTurns : TOptional<int32>(),
			bMoveAffectedDifferentBattler);
		if (Use.bHoldLock)
		{
			if (Lock == nullptr)
			{
				Lock = &User->Volatiles.AddDefaulted_GetRef();
				Lock->ConditionId = RolloutId;
				Lock->CreationOrdinal = NextConditionCreationOrdinal++;
				Lock->SourceBattlerId = User->BattlerId;
			}
			Lock->RemainingTurns = Use.RemainingLockedTurns;
			Lock->LayerCount = 1; // Resolved this turn.
		}
		else if (bWasLocked)
		{
			User->Volatiles.RemoveAll(
				[&RolloutId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == RolloutId;
				});
		}
		if (bWasLocked != Use.bHoldLock
			&& !TryAppendUserStatusEvent(
				*this, Result, ResolvedUser, RolloutId, bWasLocked ? 1 : 0, bWasLocked ? 0 : 1))
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		return true;
	}
}

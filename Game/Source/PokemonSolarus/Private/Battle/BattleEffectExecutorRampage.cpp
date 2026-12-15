#include "BattleEffectExecutorContext.h"

#include "BattleRampage.h"
#include "Battle/BattleState.h"
#include "Battle/BattleTargeting.h"
#include "Battle/BattleVolatile.h"

namespace BattleEffectExecutorRampagePrivate
{
	bool TryAppendUserStatusEvent(
		BattleEffectExecutorPrivate::FStateExecutionContext& Context,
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

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyPostMoveRampage(
		FBattleEffectExecutionResult& Result,
		EBattleEffectExecutorError& OutError)
	{
		using namespace BattleEffectExecutorRampagePrivate;
		if (!EnumHasAllFlags(Request.Move->Flags, EBattleMoveFlags::RampageLock))
		{
			return true;
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		if (User == nullptr)
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}
		if (User->CurrentHP <= 0 || User->bFainted || User->bCaptured || User->bRemoved)
		{
			return true;
		}
		FBattleBattlerTarget UserTarget;
		UserTarget.ActiveSlotId = Request.UserSlotId;
		UserTarget.BattlerId = Request.UserBattlerId;
		FBattleResolvedTarget ResolvedUser;
		if (!FBattleResolvedTarget::TryCreateBattler(UserTarget, ResolvedUser))
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}

		const FConditionId RampageId = FBattleRampageRules::GetConditionId();
		// The move connected when its damage reached another battler (or its Substitute).
		const bool bConnected = bMoveAffectedDifferentBattler;
		FBattleConditionState* Lock = FindMutableVolatile(*User, RampageId);
		if (Lock == nullptr)
		{
			if (!bConnected)
			{
				return true;
			}
			FBattleRandomContext RandomContext;
			RandomContext.BattleId = Request.BattleId;
			RandomContext.TurnId = Request.TurnId;
			RandomContext.ActionId = Request.ActionId;
			RandomContext.ResolutionId = Request.ResolutionId;
			int32 LockedTurns = 0;
			FBattleRandomDraw Draw;
			if (!FBattleRampageRules::TryRollLockedTurns(RandomContext, Random, LockedTurns, Draw))
			{
				OutError = EBattleEffectExecutorError::RandomFailure;
				return false;
			}
			FBattleConditionState Condition;
			Condition.ConditionId = RampageId;
			Condition.RemainingTurns = LockedTurns;
			Condition.LayerCount = 1; // Resolved this turn.
			Condition.CreationOrdinal = NextConditionCreationOrdinal++;
			Condition.SourceBattlerId = User->BattlerId;
			User->Volatiles.Add(MoveTemp(Condition));
			if (!TryAppendRandomDraw(ResolvedUser, Draw)
				|| !TryAppendUserStatusEvent(*this, Result, ResolvedUser, RampageId, 0, 1))
			{
				OutError = EBattleEffectExecutorError::InvalidHookResult;
				return false;
			}
			return true;
		}

		const FBattleRampageUseResult Use = FBattleRampageRules::ResolveLockedTurn(
			Lock->RemainingTurns.Get(1),
			bConnected);
		if (Use.bHoldLock)
		{
			Lock->RemainingTurns = Use.RemainingLockedTurns;
			Lock->LayerCount = 1;
			return true;
		}
		User->Volatiles.RemoveAll(
			[&RampageId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == RampageId;
			});
		if (!TryAppendUserStatusEvent(*this, Result, ResolvedUser, RampageId, 1, 0))
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		if (!Use.bConfuseUser)
		{
			return true;
		}

		// Fatigue confusion goes through the ordinary ApplyCondition checks, so an already
		// confused user, Own Tempo, or Misty Terrain stops it.
		FBattleMoveEffectDescriptor Confuse;
		Confuse.Kind = EBattleMoveEffectKind::ApplyCondition;
		Confuse.Target = EBattleEffectTarget::User;
		Confuse.ConditionId = FBattleVolatileRules::GetConfusionId();
		const FBattleEffectHookResult Eligibility = CheckEffectEligibility(Confuse, ResolvedUser);
		if (!IsRuntimeValid())
		{
			OutError = GetRuntimeError();
			return false;
		}
		if (Eligibility.Outcome != EBattleEffectExecutionOutcome::Applied)
		{
			return true;
		}
		const FBattleEffectHookResult Applied = ApplyNonHpEffect(Confuse, ResolvedUser);
		if (!IsRuntimeValid())
		{
			OutError = GetRuntimeError();
			return false;
		}
		if (Applied.Outcome != EBattleEffectExecutionOutcome::Applied || !Applied.bStateMutated)
		{
			return true;
		}
		if (!TryAppendUserStatusEvent(
				*this,
				Result,
				ResolvedUser,
				Confuse.ConditionId,
				Applied.NumericBefore.Get(0),
				Applied.NumericAfter.Get(1)))
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		return true;
	}
}

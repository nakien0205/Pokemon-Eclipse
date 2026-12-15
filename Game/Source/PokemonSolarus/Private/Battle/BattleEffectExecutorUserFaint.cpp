#include "BattleEffectExecutorContext.h"

#include "Battle/BattleState.h"
#include "Battle/BattleTargeting.h"

namespace BattleEffectExecutorUserFaintPrivate
{
	bool TryAppendUserHpEvent(
		BattleEffectExecutorPrivate::FStateExecutionContext& Context,
		FBattleEffectExecutionResult& Result,
		const EBattleEventType Type,
		const FBattleResolvedTarget& User,
		const int64 Before)
	{
		FBattleEventTarget EventTarget;
		if (!Context.TryBuildEventTarget(User, EventTarget))
		{
			return false;
		}
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = Type;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(MoveTemp(EventTarget));
		Event.NumericBefore = Before;
		Event.NumericAfter = 0;
		Event.NumericDelta = -Before;
		return true;
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyPostMoveUserFaint(
		FBattleEffectExecutionResult& Result,
		EBattleEffectExecutorError& OutError)
	{
		using namespace BattleEffectExecutorUserFaintPrivate;
		if (!EnumHasAllFlags(Request.Move->Flags, EBattleMoveFlags::UserFaintsOnUse))
		{
			return true;
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		if (User == nullptr)
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}
		// The move itself may already have knocked the user out (for example a contact ability).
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

		// Self-KO ignores Substitute, Sturdy, Focus Sash, and Magic Guard: HP is set to zero.
		const int64 PreviousHP = User->CurrentHP;
		User->CurrentHP = 0;
		User->bFainted = true;
		User->bFaintTransitionPending = true;
		if (!TryAppendUserHpEvent(*this, Result, EBattleEventType::Damage, ResolvedUser, PreviousHP)
			|| !TryAppendUserHpEvent(
				*this,
				Result,
				EBattleEventType::HPChanged,
				ResolvedUser,
				PreviousHP))
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}
		return true;
	}
}

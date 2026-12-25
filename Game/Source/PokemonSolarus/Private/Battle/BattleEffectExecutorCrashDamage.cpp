#include "BattleEffectExecutorContext.h"

#include "BattleCrashDamage.h"
#include "Battle/BattleState.h"

// Jump Kick and High Jump Kick: a miss, Protect, or an immune target costs the user HP. A move
// without a target never reaches the executor, so it does not crash.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyPostMoveCrash(
		FBattleEffectExecutionResult& Result,
		EBattleEffectExecutorError& OutError)
	{
		const FBattleMoveEffectDescriptor* Crash = BattleCrashDamage::FindCrashEffect(*Request.Move);
		if (Crash == nullptr
			|| Result.CompletedHitsPerDamageTarget.IsEmpty()
			|| Result.CompletedHitsPerDamageTarget.ContainsByPredicate(
				[](const int32 CompletedHits) { return CompletedHits > 0; }))
		{
			return true;
		}

		FBattleBattlerTarget UserTarget;
		UserTarget.ActiveSlotId = Request.UserSlotId;
		UserTarget.BattlerId = Request.UserBattlerId;
		FBattleResolvedTarget User;
		FBattleEventTarget EventTarget;
		int32 CurrentHP = 0;
		int32 MaximumHP = 0;
		if (!FBattleResolvedTarget::TryCreateBattler(UserTarget, User)
			|| !TryBuildEventTarget(User, EventTarget)
			|| !TryGetHp(User, CurrentHP, MaximumHP))
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}
		const FBattleEffectHookResult Eligibility = CheckEffectEligibility(*Crash, User);
		if (!IsRuntimeValid())
		{
			OutError = GetRuntimeError();
			return false;
		}
		if (Eligibility.Outcome != EBattleEffectExecutionOutcome::Applied)
		{
			return true;  // Magic Guard, or a user that is already gone.
		}

		const FBattleEffectHookResult Applied = ApplyHpDelta(
			User, -BattleCrashDamage::GetDamage(*Crash, MaximumHP));
		if (Applied.Outcome != EBattleEffectExecutionOutcome::Applied || !Applied.bStateMutated)
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		// No hit index: this is not a hit of the move.
		for (const EBattleEventType Type : {EBattleEventType::Damage, EBattleEventType::HPChanged})
		{
			FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
			Event.Type = Type;
			Event.Cause = EBattleEventCause::Move;
			Event.Outcome = EBattleEffectExecutionOutcome::Applied;
			Event.Targets.Add(EventTarget);
			Event.NumericBefore = Applied.NumericBefore;
			Event.NumericAfter = Applied.NumericAfter;
			Event.NumericDelta = Applied.NumericDelta;
		}
		RunImmediateUpdate(User);
		if (!IsRuntimeValid())
		{
			OutError = GetRuntimeError();
			return false;
		}
		return true;
	}
}

#pragma once

#include "Battle/BattleEffectExecutor.h"
#include "BattleEngineAbilityStatChange.h"
#include "BattleFaintOutcomeResolver.h"

/** Moxie (Gen VII): Attack rises by one stage per battler the holder's move damage knocked out. */
namespace BattleEngineAbilityMoxie
{
	/** Counts knockouts by the move itself; the user, recoil, items, and hazards never count. */
	inline int32 CountMoveKnockouts(
		const FBattleFaintOutcomeResolution& Faints,
		const FBattleEffectExecutionResult& Effects,
		const FBattlerId UserId)
	{
		int32 Count = 0;
		for (const FBattleFaintTransitionRecord& Faint : Faints.Faints)
		{
			if (Faint.Target.BattlerId != UserId
				&& Effects.Events.IsValidIndex(Faint.EffectEventIndex)
				&& Effects.Events[Faint.EffectEventIndex].Cause == EBattleEventCause::Move
				&& !Effects.Events[Faint.EffectEventIndex].SourceOverride.IsSet())
			{
				++Count;
			}
		}
		return Count;
	}

	/** Applies the boost after the faints are published; a user that left or a finished battle gets none. */
	template <typename TState>
	bool TryApplyAfterKnockouts(
		TState& State,
		const FBattlerId UserId,
		const FBattleFaintOutcomeResolution& Faints,
		const FBattleEffectExecutionResult& Effects,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		TArray<FBattleEvent>& Events)
	{
		const FBattleBattlerState* User = State.FindBattler(UserId);
		if (User == nullptr)
		{
			return false;
		}
		const int32 Delta = FBattleAbilityRules::GetMoxieAttackDelta(
			User->AbilityId, User->bAbilitySuppressed,
			CountMoveKnockouts(Faints, Effects, UserId));
		if (Delta == 0 || Faints.bBattleEnded || User->CurrentHP <= 0
			|| User->bFainted || User->bRemoved
			|| BattleEngineCommonPrivate::FindActiveForBattler(State, UserId) == nullptr)
		{
			return true;
		}
		return BattleEngineAbilityStatChange::TryApply(
			State, UserId, {EBattleStat::Attack, Delta}, EBattleTriggerPhase::AfterDamage,
			ResolutionId, ActionId, EBattleActionKind::Fight, Events);
	}
}

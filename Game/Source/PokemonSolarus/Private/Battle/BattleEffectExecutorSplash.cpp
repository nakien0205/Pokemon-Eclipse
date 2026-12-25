#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "BattleState.h"

// Flame Burst: every ally of the target loses a fraction of its maximum HP. The target's own
// state, and the ally's Protect and Substitute, do not matter; the ally's Magic Guard does.

namespace BattleEffectExecutorPrivate
{
	TArray<FBattleResolvedTarget> FStateExecutionContext::FindSplashTargets(
		const FBattleResolvedTarget& Target) const
	{
		TArray<FBattleResolvedTarget> Result;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Result;
		}
		const FActiveSlotId TargetSlotId = Target.GetBattler().ActiveSlotId;
		for (const FBattleActivePositionState& Position : ActivePositions)
		{
			const FBattleBattlerState* Ally = Position.bAvailable && Position.BattlerId.IsValid()
				&& Position.ActiveSlotId != TargetSlotId
				&& Position.ActiveSlotId.GetSide() == TargetSlotId.GetSide()
				? FindBattler(Position.BattlerId) : nullptr;
			if (Ally == nullptr || Ally->CurrentHP <= 0 || Ally->bFainted
				|| Ally->bCaptured || Ally->bRemoved
				|| FBattleAbilityRules::ShouldMagicGuardPreventDamage(
					Ally->AbilityId, EBattleHPChangeSourceKind::OtherIndirect,
					Ally->bAbilitySuppressed))
			{
				continue;
			}
			FBattleBattlerTarget Facts;
			Facts.BattlerId = Ally->BattlerId;
			Facts.ActiveSlotId = Position.ActiveSlotId;
			FBattleResolvedTarget Resolved;
			if (FBattleResolvedTarget::TryCreateBattler(Facts, Resolved))
			{
				Result.Add(MoveTemp(Resolved));
			}
		}
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplySplash(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target)
	{
		for (const FBattleResolvedTarget& AllyTarget : FindSplashTargets(Target))
		{
			if (!TryDamageBySplash(Effect, AllyTarget))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	bool FStateExecutionContext::TryDamageBySplash(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& AllyTarget)
	{
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		int32 CurrentHP = 0;
		int32 MaximumHP = 0;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr || User == nullptr
			|| Effect.MagnitudeNumerator <= 0 || Effect.MagnitudeDenominator <= 0
			|| !TryGetHp(AllyTarget, CurrentHP, MaximumHP)
			|| !TryBuildEventTarget(AllyTarget, EventTarget))
		{
			return false;
		}
		const int32 Damage = FMath::Max(1, static_cast<int32>(
			static_cast<int64>(MaximumHP) * Effect.MagnitudeNumerator / Effect.MagnitudeDenominator));
		FBattleEffectHookResult Applied;
		{
			TGuardValue<bool> SplashScope(bApplyingSplashDamage, true);
			Applied = ApplyHpDelta(AllyTarget, -Damage);
		}
		if (Applied.Outcome != EBattleEffectExecutionOutcome::Applied)
		{
			return false;
		}
		// The explicit source and the missing hit index mark this as something other than a hit of
		// the move, so Moxie, Revenge, and Avalanche do not count it.
		FBattleEventSource Source;
		Source.TrainerId = User->TrainerId;
		Source.BattlerId = User->BattlerId;
		Source.ActiveSlotId = Request.UserSlotId;
		Source.DefinitionId = Request.Move->Id.GetDefinitionId();
		for (const EBattleEventType Type : {EBattleEventType::Damage, EBattleEventType::HPChanged})
		{
			FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
			Event.Type = Type;
			Event.Cause = EBattleEventCause::Move;
			Event.Outcome = EBattleEffectExecutionOutcome::Applied;
			Event.SourceOverride = Source;
			Event.Targets.Add(EventTarget);
			Event.NumericBefore = Applied.NumericBefore;
			Event.NumericAfter = Applied.NumericAfter;
			Event.NumericDelta = Applied.NumericDelta;
		}
		RunImmediateUpdate(AllyTarget);
		return IsRuntimeValid();
	}
}

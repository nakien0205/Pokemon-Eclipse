#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"

// Justified, Rattled, and Weak Armor (Gen VII): each damaging hit that reaches the living
// holder changes the holder's own stat stages.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyHitStatReaction(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		const bool bReachedHolder,
		const uint16 HitIndex)
	{
		FBattleBattlerState* Holder = FindMutableBattler(Target.GetBattler().BattlerId);
		if (Holder == nullptr)
		{
			return false;
		}
		if (!bReachedHolder || Holder->CurrentHP <= 0 || Holder->bFainted)
		{
			return true;
		}
		TArray<FBattleAbilityStatChange> Requested;
		FBattleAbilityRules::GetHitStatReaction(
			Holder->AbilityId, Holder->bAbilitySuppressed, Move.Type, Move.Category, Requested);

		struct FAppliedChange
		{
			EBattleStat Stat;
			FBattleStatStageChangeResult Result;
		};
		TArray<FAppliedChange> Applied;
		for (const FBattleAbilityStatChange& Change : Requested)
		{
			const FBattleStatStageChangeResult Result =
				Holder->Stages.ApplyChange(Change.Stat, Change.Delta);
			if (Result.Outcome == EBattleStatStageChangeOutcome::Invalid)
			{
				return false;
			}
			if (Result.Outcome == EBattleStatStageChangeOutcome::Applied)
			{
				Applied.Add({Change.Stat, Result});
			}
		}
		if (Applied.IsEmpty())
		{
			return true;
		}

		FBattleAbilityItemEffectRequest AbilityRequest;
		FBattleEventSource Source;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr
			|| !TryBuildAbilityEventSource(*Holder, Source)
			|| !TryBuildEventTarget(Target, EventTarget)
			|| !TryGetAbilityEffectRequest(*Holder, EBattleTriggerPhase::AfterDamage,
				EBattleAbilityItemHookPoint::AfterDamage, AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, *Holder))
		{
			return false;
		}
		for (const FAppliedChange& Change : Applied)
		{
			FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
			Event.Type = EBattleEventType::StatStageChanged;
			Event.Cause = EBattleEventCause::Rule;
			Event.Outcome = EBattleEffectExecutionOutcome::Applied;
			Event.SourceOverride = Source;
			Event.Targets.Add(EventTarget);
			Event.AffectedStat = Change.Stat;
			Event.NumericBefore = Change.Result.PreviousStage;
			Event.NumericAfter = Change.Result.NewStage;
			Event.NumericDelta = Change.Result.AppliedDelta;
			Event.HitIndex = HitIndex;
			Event.HitCount = HitIndex;
		}
		return true;
	}
}

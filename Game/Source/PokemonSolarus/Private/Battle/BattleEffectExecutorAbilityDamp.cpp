#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleState.h"

// Gen VII Damp: a self-fainting move (UserFaintsOnUse) fails before it does anything while
// an active battler with Damp is on the field, so the user keeps its HP. The first Damp
// holder in active-slot order is credited. A Mold Breaker user ignores Damp. Aftermath asks
// the same holder search.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryFindActiveDampHolder(
		const FBattleBattlerState*& OutHolder,
		FActiveSlotId& OutSlotId) const
	{
		OutHolder = nullptr;
		TArray<const FBattleActivePositionState*> Positions;
		for (const FBattleActivePositionState& Position : ActivePositions)
		{
			if (Position.bAvailable && Position.BattlerId.IsValid())
			{
				Positions.Add(&Position);
			}
		}
		Positions.Sort([](const FBattleActivePositionState& Left, const FBattleActivePositionState& Right)
			{
				return Left.ActiveSlotId.GetSide() != Right.ActiveSlotId.GetSide()
					? Left.ActiveSlotId.GetSide() < Right.ActiveSlotId.GetSide()
					: Left.ActiveSlotId.GetPosition() < Right.ActiveSlotId.GetPosition();
			});
		for (const FBattleActivePositionState* Position : Positions)
		{
			const FBattleBattlerState* Holder = FindBattler(Position->BattlerId);
			if (Holder == nullptr)
			{
				return false;
			}
			if (Holder->AbilityId != FBattleAbilityRules::GetDampId()
				|| Holder->CurrentHP <= 0 || Holder->bFainted)
			{
				continue;
			}
			bool bIgnored = false;
			if (!TryIsAbilityHookIgnoredForMove(*Holder, EBattleTriggerPhase::BeforeHit,
					EBattleAbilityItemHookPoint::ActionEligibility, bIgnored))
			{
				return false;
			}
			if (!FBattleAbilityRules::ShouldDampPreventMove(
					Holder->AbilityId, Holder->bAbilitySuppressed, bIgnored, true))
			{
				continue;
			}
			OutHolder = Holder;
			OutSlotId = Position->ActiveSlotId;
			return true;
		}
		return true;
	}

	bool FStateExecutionContext::TryApplyDampPrevention(
		FBattleEffectExecutionResult& Result,
		bool& bOutPrevented,
		EBattleEffectExecutorError& OutError)
	{
		bOutPrevented = false;
		if (Request.Move == nullptr
			|| !EnumHasAllFlags(Request.Move->Flags, EBattleMoveFlags::UserFaintsOnUse))
		{
			return true;
		}
		const FBattleBattlerState* Holder = nullptr;
		FActiveSlotId HolderSlotId;
		if (!TryFindActiveDampHolder(Holder, HolderSlotId))
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		if (Holder == nullptr)
		{
			return true;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		FBattleEventTarget EventTarget;
		EventTarget.TrainerId = Holder->TrainerId;
		EventTarget.BattlerId = Holder->BattlerId;
		EventTarget.ActiveSlotId = HolderSlotId;
		if (!TryGetAbilityEffectRequest(*Holder, EBattleTriggerPhase::BeforeHit,
				EBattleAbilityItemHookPoint::ActionEligibility, AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, *Holder))
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		// The battle text reports the prevented move as an immunity of the Damp holder.
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::Immunity;
		Event.Cause = EBattleEventCause::Rule;
		Event.Outcome = EBattleEffectExecutionOutcome::Immune;
		Event.Targets.Add(MoveTemp(EventTarget));
		FBattleEventSource Source;
		Source.TrainerId = Holder->TrainerId;
		Source.BattlerId = Holder->BattlerId;
		Source.ActiveSlotId = HolderSlotId;
		Source.DefinitionId = Holder->AbilityId.GetDefinitionId();
		Event.SourceOverride = MoveTemp(Source);
		Result.bValid = true;
		bOutPrevented = true;
		return true;
	}
}

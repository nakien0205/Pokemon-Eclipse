#pragma once

#include "Battle/BattleAbility.h"
#include "BattleEngineAbilityScouting.h"
#include "BattleEngineCheckpointState.h"
#include "BattleEngineEvents.h"
#include "BattleEngineStatusAbilityUpdate.h"
#include "BattleEngineTriggerRuntime.h"

/**
 * Trace (Gen VII): on entry the holder's Ability becomes a copy of one opponent's until it leaves
 * the field. A holder that finds nothing to copy keeps Trace and copies the first copyable
 * Ability that appears on the other side.
 */
namespace BattleEngineAbilityTrace
{
	/** Living active opponents whose Ability Trace may copy, in active-position order. */
	template <typename TState>
	TArray<const FBattleActivePositionState*> FindCopyableOpponents(
		const TState& State,
		const EBattleSide OwnerSide)
	{
		TArray<const FBattleActivePositionState*> Opponents =
			BattleEngineAbilityScouting::FindOpponents(State, OwnerSide);
		Opponents.RemoveAll([&State](const FBattleActivePositionState* Opponent)
			{
				return !FBattleAbilityRules::CanTraceCopy(
					State.FindBattler(Opponent->BattlerId)->AbilityId);
			});
		return Opponents;
	}

	/** The first active Trace holder that now has something to copy; invalid when there is none. */
	template <typename TState>
	FBattlerId FindReadyHolder(const TState& State)
	{
		for (const FBattleActivePositionState& Active : State.ActivePositions)
		{
			const FBattleBattlerState* Holder = Active.bAvailable
				? State.FindBattler(Active.BattlerId)
				: nullptr;
			if (Holder != nullptr
				&& Holder->AbilityId == FBattleAbilityRules::GetTraceId()
				&& !Holder->bAbilitySuppressed
				&& Holder->CurrentHP > 0 && !Holder->bFainted
				&& !Holder->bCaptured && !Holder->bRemoved
				&& !FindCopyableOpponents(State, Active.ActiveSlotId.GetSide()).IsEmpty())
			{
				return Holder->BattlerId;
			}
		}
		return FBattlerId();
	}

	/** Marks one battler's Ability as revealed and publishes it. */
	template <typename TState>
	bool TryRevealAbility(
		TState& State,
		const FBattleActivePositionState& Revealed,
		const FAbilityId& AbilityId,
		const FResolutionId ResolutionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		FBattleTriggerSourceDefinition Definition;
		FBattleTriggerSubject Subject;
		bool bFirstPublicReveal = false;
		EBattleAbilityItemHookError Error = EBattleAbilityItemHookError::None;
		if (!FBattleTriggerSourceDefinition::TryCreateAbility(AbilityId, Definition)
			|| !FBattleTriggerSubject::TryCreateBattler(Revealed.BattlerId, Subject)
			|| !State.AbilityItemRevealTracker.TryRecordPublicReveal(
				Definition, Subject, bFirstPublicReveal, Error))
		{
			return false;
		}
		BattleEngineAbilityScouting::AppendRevealEvent(
			State, EBattleEventType::AbilityRevealed, Revealed,
			AbilityId.GetDefinitionId(), ResolutionId, ActionKind, Events);
		return true;
	}

	/** Picks one candidate; two or more are drawn between. */
	template <typename TState>
	bool TryChooseOpponent(
		TState& State,
		const TArray<const FBattleActivePositionState*>& Candidates,
		const FResolutionId ResolutionId,
		const FBattleActivePositionState*& OutChosen)
	{
		OutChosen = Candidates[0];
		if (Candidates.Num() == 1)
		{
			return true;
		}
		const BattleEngineCheckpointStatePrivate::FCheckpointRandomSource Source =
			BattleEngineCheckpointStatePrivate::GetRandomSource(State);
		FBattleRandomContext Context;
		Context.BattleId = State.Setup.GetBattleId();
		Context.TurnId = State.TurnId;
		Context.ActionId = Source.ActionId;
		Context.ResolutionId = ResolutionId;
		Context.RulePurpose = FBattleAbilityRules::GetTraceRulePurpose();
		FBattleRandomDraw Draw;
		if (Source.Random == nullptr
			|| !Source.Random->TryDrawUniform(
				0, static_cast<uint32>(Candidates.Num() - 1), Context, Draw))
		{
			return false;
		}
		OutChosen = Candidates[static_cast<int32>(Draw.Result)];
		return true;
	}

	/**
	 * Resolves one dispatched Trace entry for its active, living owner. bOutCopied tells the caller
	 * to resolve the owner's entry again, because the copied Ability enters now.
	 */
	template <typename TState>
	bool TryResolveEntry(
		TState& State,
		const FBattleTriggerEffectRequest& Request,
		FBattleBattlerState& Owner,
		const FBattleActivePositionState& OwnerActive,
		const FResolutionId ResolutionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events,
		bool& bOutCopied)
	{
		using namespace BattleEngineTriggerRuntimePrivate;
		bOutCopied = false;
		const TArray<const FBattleActivePositionState*> Candidates =
			FindCopyableOpponents(State, OwnerActive.ActiveSlotId.GetSide());
		const bool bApplies = !Owner.bAbilitySuppressed && !Candidates.IsEmpty();
		const FBattleActivePositionState* Traced = nullptr;
		if (bApplies && !TryChooseOpponent(State, Candidates, ResolutionId, Traced))
		{
			return false;
		}
		TOptional<FBattleAbilityItemActivationFact> Fact;
		if (!TryRecordAbilityActivation(State, Request,
				bApplies ? EBattleAbilityItemActivationOutcome::Applied
					: Owner.bAbilitySuppressed
						? EBattleAbilityItemActivationOutcome::Suppressed
						: EBattleAbilityItemActivationOutcome::Ineligible,
				Fact))
		{
			return false;
		}
		if (!bApplies)
		{
			return true;
		}
		if (!Fact.IsSet())
		{
			return false;
		}
		FBattleEventTarget Target;
		Target.TrainerId = Traced->TrainerId;
		Target.BattlerId = Traced->BattlerId;
		Target.ActiveSlotId = Traced->ActiveSlotId;
		Events.Add(BattleEngineEventsPrivate::MakeAbilityActivationEvent(
			State, ResolutionId, FActionId(), ActionKind, Request, Fact.GetValue(), &Target));

		const FAbilityId TraceId = Owner.AbilityId;
		const FAbilityId CopiedAbilityId = State.FindBattler(Traced->BattlerId)->AbilityId;
		if (!TryCleanupAbilityTriggers(
				State, TraceId, Owner.BattlerId, EBattleTriggerCleanupReason::Removal))
		{
			return false;
		}
		Owner.ReplaceAbility(CopiedAbilityId);
		bOutCopied = true;
		return TryRevealAbility(State, *Traced, CopiedAbilityId, ResolutionId, ActionKind, Events)
			&& TryRevealAbility(State, OwnerActive, CopiedAbilityId, ResolutionId, ActionKind, Events)
			&& TryRegisterAbilityTriggers(State, Owner.BattlerId)
			&& BattleEngineStatusAbilityUpdate::TryCureBeforeItemOrAction(
				State, Owner.BattlerId, EBattleTriggerPhase::SwitchIn,
				ResolutionId, FActionId(), ActionKind, Events);
	}
}

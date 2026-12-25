#pragma once

#include "Battle/BattleAbility.h"
#include "BattleEngineCheckpointState.h"
#include "BattleEngineEvents.h"
#include "BattleEngineTriggerRuntime.h"

/** Entry abilities that read the opponents (Gen VII): Frisk, Forewarn, and Anticipation. */
namespace BattleEngineAbilityScouting
{
	/** Living active opponents of one side, in active-position order. */
	template <typename TState>
	TArray<const FBattleActivePositionState*> FindOpponents(
		const TState& State,
		const EBattleSide OwnerSide)
	{
		TArray<const FBattleActivePositionState*> Opponents;
		for (const FBattleActivePositionState& Active : State.ActivePositions)
		{
			const FBattleBattlerState* Opponent = State.FindBattler(Active.BattlerId);
			if (Active.bAvailable && Active.ActiveSlotId.GetSide() != OwnerSide
				&& Opponent != nullptr && Opponent->CurrentHP > 0 && !Opponent->bFainted
				&& !Opponent->bCaptured && !Opponent->bRemoved)
			{
				Opponents.Add(&Active);
			}
		}
		return Opponents;
	}

	/** Publishes one battler's move, held item, or ability as known, without any use of it. */
	template <typename TState>
	void AppendRevealEvent(
		TState& State,
		const EBattleEventType Type,
		const FBattleActivePositionState& Revealed,
		const FDefinitionId& DefinitionId,
		const FResolutionId ResolutionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		FBattleEventSpec Spec;
		Spec.EventOrdinal = State.NextEventOrdinal;
		Spec.BattleId = State.Setup.GetBattleId();
		Spec.TurnId = State.TurnId;
		Spec.ResolutionId = ResolutionId;
		Spec.Type = Type;
		Spec.Cause = Type == EBattleEventType::MoveRevealed
			? EBattleEventCause::Move
			: Type == EBattleEventType::ItemRevealed
				? EBattleEventCause::Item
				: EBattleEventCause::Rule;
		Spec.CauseActionKind = ActionKind;
		Spec.Source.TrainerId = Revealed.TrainerId;
		Spec.Source.BattlerId = Revealed.BattlerId;
		Spec.Source.ActiveSlotId = Revealed.ActiveSlotId;
		Spec.Source.DefinitionId = DefinitionId;
		FBattleEventTarget& Target = Spec.Targets.AddDefaulted_GetRef();
		Target.TrainerId = Revealed.TrainerId;
		Target.BattlerId = Revealed.BattlerId;
		Target.ActiveSlotId = Revealed.ActiveSlotId;
		Spec.Visibility.Level = EBattleVisibilityLevel::Public;
		Spec.Visibility.bRevealSourceDefinition = true;
		FBattleEvent Event;
		const bool bCreated = FBattleEvent::TryCreate(Spec, Event);
		check(bCreated);
		++State.NextEventOrdinal;
		Events.Add(MoveTemp(Event));
	}

	struct FScoutedMove
	{
		const FBattleActivePositionState* Opponent = nullptr;
		FMoveId MoveId;
	};

	/** Forewarn: the opponents' strongest move; equally strong moves are drawn between. */
	template <typename TState>
	bool TryFindForewarnMove(
		TState& State,
		const TArray<const FBattleActivePositionState*>& Opponents,
		const FResolutionId ResolutionId,
		TOptional<FScoutedMove>& OutMove)
	{
		OutMove.Reset();
		int32 StrongestPower = 0;
		TArray<FScoutedMove> Strongest;
		for (const FBattleActivePositionState* Opponent : Opponents)
		{
			for (const FBattleMoveSlotState& Slot : State.FindBattler(Opponent->BattlerId)->Moves)
			{
				const FBattleMoveDefinition* Move = State.Catalog.FindMove(Slot.MoveId);
				const int32 Power = Move != nullptr
					? FBattleAbilityRules::GetForewarnMovePower(*Move)
					: 0;
				if (Power <= 0 || Power < StrongestPower)
				{
					continue;
				}
				if (Power > StrongestPower)
				{
					Strongest.Reset();
					StrongestPower = Power;
				}
				Strongest.Add({Opponent, Slot.MoveId});
			}
		}
		if (Strongest.IsEmpty())
		{
			return true;
		}
		int32 Index = 0;
		if (Strongest.Num() > 1)
		{
			const BattleEngineCheckpointStatePrivate::FCheckpointRandomSource Source =
				BattleEngineCheckpointStatePrivate::GetRandomSource(State);
			FBattleRandomContext Context;
			Context.BattleId = State.Setup.GetBattleId();
			Context.TurnId = State.TurnId;
			Context.ActionId = Source.ActionId;
			Context.ResolutionId = ResolutionId;
			Context.RulePurpose = FBattleAbilityRules::GetForewarnRulePurpose();
			FBattleRandomDraw Draw;
			if (Source.Random == nullptr
				|| !Source.Random->TryDrawUniform(
					0, static_cast<uint32>(Strongest.Num() - 1), Context, Draw))
			{
				return false;
			}
			Index = static_cast<int32>(Draw.Result);
		}
		OutMove = Strongest[Index];
		return true;
	}

	/** Anticipation: whether any opponent knows a move that threatens the holder. */
	template <typename TState>
	bool TryFindAnticipationThreat(
		const TState& State,
		const FBattleBattlerState& Owner,
		const TArray<const FBattleActivePositionState*>& Opponents,
		bool& bOutThreat)
	{
		bOutThreat = false;
		const FBattleSpeciesFormDefinition* Species =
			State.Catalog.FindSpeciesForm(Owner.SpeciesFormId);
		if (Species == nullptr)
		{
			return false;
		}
		for (const FBattleActivePositionState* Opponent : Opponents)
		{
			for (const FBattleMoveSlotState& Slot : State.FindBattler(Opponent->BattlerId)->Moves)
			{
				const FBattleMoveDefinition* Move = State.Catalog.FindMove(Slot.MoveId);
				if (Move == nullptr)
				{
					continue;
				}
				FBattleTypeEffectiveness Effectiveness{1, 1};
				const bool bFound = Species->SecondaryType == EPokemonType::Invalid
					? State.Catalog.GetTypeChart().TryGetEffectiveness(
						Move->Type, Species->PrimaryType, Effectiveness)
					: State.Catalog.GetTypeChart().TryGetDualEffectiveness(
						Move->Type, Species->PrimaryType, Species->SecondaryType, Effectiveness);
				if (!bFound)
				{
					return false;
				}
				bOutThreat |= FBattleAbilityRules::IsAnticipationThreat(*Move, Effectiveness);
			}
		}
		return true;
	}

	/** Frisk: marks the opponent's item as revealed in the ledger and the reveal tracker. */
	template <typename TState>
	bool TryRevealItem(TState& State, const FBattlerId BattlerId)
	{
		FBattleTriggerSourceDefinition Definition;
		FBattleTriggerSubject Subject;
		bool bFirstPublicReveal = false;
		EBattleAbilityItemHookError Error = EBattleAbilityItemHookError::None;
		return FBattleTriggerSourceDefinition::TryCreateItem(
				State.FindBattler(BattlerId)->HeldItem.CurrentItemId, Definition)
			&& FBattleTriggerSubject::TryCreateBattler(BattlerId, Subject)
			&& State.AbilityItemRevealTracker.TryRecordPublicReveal(
				Definition, Subject, bFirstPublicReveal, Error)
			&& BattleEngineTriggerRuntimePrivate::TryRevealHeldItem(State, BattlerId);
	}

	/** Resolves one dispatched entry request for its active, living owner. */
	template <typename TState>
	bool TryResolveEntry(
		TState& State,
		const FBattleTriggerEffectRequest& Request,
		const FBattleBattlerState& Owner,
		const FBattleActivePositionState& OwnerActive,
		const FResolutionId ResolutionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(Owner.AbilityId);
		TArray<const FBattleActivePositionState*> Opponents =
			FindOpponents(State, OwnerActive.ActiveSlotId.GetSide());
		TOptional<FScoutedMove> Forewarned;
		bool bApplies = false;
		if (Owner.bAbilitySuppressed)
		{
			Opponents.Reset();
		}
		else if (Kind == EBattleAbilityKind::Frisk)
		{
			Opponents.RemoveAll([&State](const FBattleActivePositionState* Opponent)
				{
					return !BattleEngineCommonPrivate::IsHeldItemActive(
						*State.FindBattler(Opponent->BattlerId));
				});
			bApplies = !Opponents.IsEmpty();
		}
		else if (Kind == EBattleAbilityKind::Forewarn)
		{
			if (!TryFindForewarnMove(State, Opponents, ResolutionId, Forewarned))
			{
				return false;
			}
			bApplies = Forewarned.IsSet();
		}
		else if (!TryFindAnticipationThreat(State, Owner, Opponents, bApplies))
		{
			return false;
		}

		TOptional<FBattleAbilityItemActivationFact> Fact;
		if (!BattleEngineTriggerRuntimePrivate::TryRecordAbilityActivation(State, Request,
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
		Events.Add(BattleEngineEventsPrivate::MakeAbilityActivationEvent(
			State, ResolutionId, FActionId(), ActionKind, Request, Fact.GetValue()));
		if (Forewarned.IsSet())
		{
			AppendRevealEvent(State, EBattleEventType::MoveRevealed, *Forewarned->Opponent,
				Forewarned->MoveId.GetDefinitionId(), ResolutionId, ActionKind, Events);
		}
		else if (Kind == EBattleAbilityKind::Frisk)
		{
			for (const FBattleActivePositionState* Opponent : Opponents)
			{
				const FDefinitionId ItemId = State.FindBattler(Opponent->BattlerId)
					->HeldItem.CurrentItemId.GetDefinitionId();
				if (!TryRevealItem(State, Opponent->BattlerId))
				{
					return false;
				}
				AppendRevealEvent(State, EBattleEventType::ItemRevealed, *Opponent,
					ItemId, ResolutionId, ActionKind, Events);
			}
		}
		return true;
	}
}

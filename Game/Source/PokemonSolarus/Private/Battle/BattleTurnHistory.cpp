#include "BattleTurnHistory.h"

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDefinitionCatalog.h"
#include "BattleState.h"

namespace BattleTurnHistoryPrivate
{
	bool Targets(const FBattleEvent& Event, const FBattlerId BattlerId)
	{
		return Event.GetTargets().ContainsByPredicate(
			[BattlerId](const FBattleEventTarget& Target) { return Target.BattlerId == BattlerId; });
	}

	/** The battler entered or left the field, so its earlier history no longer counts. */
	bool IsFieldChange(const FBattleEvent& Event, const FBattlerId BattlerId)
	{
		return (Event.GetType() == EBattleEventType::EnteredActiveSlot
				|| Event.GetType() == EBattleEventType::LeftActiveSlot)
			&& Targets(Event, BattlerId);
	}

	bool IsHPLoss(const FBattleEvent& Event, const FBattlerId BattlerId)
	{
		return Event.GetType() == EBattleEventType::HPChanged
			&& Event.GetNumericDelta().Get(0) < 0
			&& Targets(Event, BattlerId);
	}

	bool IsStruggleRecoil(const FBattleEvent& Event, const FBattlerId BattlerId)
	{
		return Event.GetCause() == EBattleEventCause::Move
			&& Event.GetSource().BattlerId == BattlerId
			&& !Event.GetHitIndex().IsSet()
			&& Event.GetSource().DefinitionId
				== FBattleBuiltInMoveDefinitions::GetStruggleMoveId().GetDefinitionId();
	}

	/** Struggle, which is Physical, has no catalog row; every other move the battler used has one. */
	EBattleMoveCategory GetCategory(
		const FDefinitionId& MoveDefinitionId,
		const FBattleDefinitionCatalog& Catalog)
	{
		FMoveId MoveId;
		const FBattleMoveDefinition* Move = FMoveId::TryCreate(MoveDefinitionId.GetName(), MoveId)
			? Catalog.FindMove(MoveId) : nullptr;
		return Move == nullptr ? EBattleMoveCategory::Physical : Move->Category;
	}

	/** The last event of the current turn in which a matching move's hit took HP from the battler. */
	const FBattleEvent* FindLastHit(
		const TConstArrayView<FBattleEvent> Events,
		const uint64 CurrentTurn,
		const FBattlerId BattlerId,
		const TFunctionRef<bool(const FBattleEvent&)> Matches)
	{
		for (int32 Index = Events.Num() - 1; Index >= 0; --Index)
		{
			const FBattleEvent& Event = Events[Index];
			if (Event.GetTurnId().GetValue() < CurrentTurn || IsFieldChange(Event, BattlerId))
			{
				return nullptr;
			}
			// Only a move's own hits carry a hit index; recoil and contact damage do not.
			if (IsHPLoss(Event, BattlerId)
				&& Event.GetCause() == EBattleEventCause::Move
				&& Event.GetHitIndex().IsSet()
				&& Matches(Event))
			{
				return &Event;
			}
		}
		return nullptr;
	}

	/** A change a status move makes when it works. */
	bool IsMoveChange(const EBattleEventType Type)
	{
		switch (Type)
		{
		case EBattleEventType::Healing:
		case EBattleEventType::StatusChanged:
		case EBattleEventType::StatStageChanged:
		case EBattleEventType::FieldEffectChanged:
		case EBattleEventType::Switched:
		case EBattleEventType::ItemRemoved:
		case EBattleEventType::ItemRestored:
		case EBattleEventType::ItemTransferred:
		case EBattleEventType::TargetRedirectionRegistered:
		case EBattleEventType::ActionPowerModifierRegistered:
		case EBattleEventType::Transformed:
		case EBattleEventType::StatStagesReset:
		case EBattleEventType::StatStagesCopied:
		case EBattleEventType::StatStagesSwapped:
		case EBattleEventType::TypeChanged:
		case EBattleEventType::AbilityChanged:
		case EBattleEventType::AbilitySuppressed:
		case EBattleEventType::Escaped:
			return true;
		default:
			return false;
		}
	}

	/** A reason a move did nothing to a target. Protect is not one of them. */
	bool IsMoveFailure(const EBattleEventType Type)
	{
		switch (Type)
		{
		case EBattleEventType::Missed:
		case EBattleEventType::Immunity:
		case EBattleEventType::Unreachable:
		case EBattleEventType::EffectBlocked:
		case EBattleEventType::EffectFailed:
		case EBattleEventType::EffectCapped:
		case EBattleEventType::EffectPrevented:
			return true;
		default:
			return false;
		}
	}

	/** What the events of one Fight action say about its result. */
	struct FFightActionRecord
	{
		FActionId ActionId;
		FResolutionId StartedIn;
		FResolutionId CanceledIn;
		FResolutionId CompletedIn;
		bool bDisobeyed = false;
		bool bMoveUsed = false;
		bool bDamagingMove = false;
		bool bHit = false;
		bool bChanged = false;
		bool bFailureReported = false;

		void Read(
			const FBattleEvent& Event,
			const FBattlerId BattlerId,
			const FBattleDefinitionCatalog& Catalog)
		{
			const EBattleEventType Type = Event.GetType();
			const bool bFromBattler = Event.GetSource().BattlerId == BattlerId;
			if (Type == EBattleEventType::ActionStarted && bFromBattler
				&& Event.GetCauseActionKind() == EBattleActionKind::Fight)
			{
				*this = FFightActionRecord();
				ActionId = Event.GetActionId();
				StartedIn = Event.GetResolutionId();
				return;
			}
			if (!ActionId.IsValid() || Event.GetActionId() != ActionId)
			{
				return;
			}
			switch (Type)
			{
			case EBattleEventType::ObedienceRefused:
				bDisobeyed = true;
				return;
			case EBattleEventType::MoveUsed:
				bMoveUsed = true;
				bDamagingMove = GetCategory(Event.GetSource().DefinitionId, Catalog)
					!= EBattleMoveCategory::Status;
				return;
			case EBattleEventType::ActionCanceled:
				CanceledIn = Event.GetResolutionId();
				return;
			case EBattleEventType::ActionCompleted:
				CompletedIn = Event.GetResolutionId();
				return;
			default:
				break;
			}
			if (!bMoveUsed)
			{
				return;
			}
			bHit |= bFromBattler && Type == EBattleEventType::Damage && Event.GetHitIndex().IsSet();
			bChanged |= bFromBattler
				&& (Event.GetCause() == EBattleEventCause::Move || Type == EBattleEventType::Switched)
				&& IsMoveChange(Type);
			// A stat already at its limit never makes an attack fail (Skull Bash while it charges).
			bFailureReported |= IsMoveFailure(Type)
				&& !(bDamagingMove && Type == EBattleEventType::EffectCapped);
		}

		bool Failed() const
		{
			if (!StartedIn.IsValid() || !CompletedIn.IsValid())
			{
				return false;
			}
			if (bDisobeyed)
			{
				return true;
			}
			// A rejected checkpoint attempt also records a cancellation, but never a completion.
			const bool bCanceled = CanceledIn == CompletedIn;
			if (!bMoveUsed)
			{
				// Only recharging is denied in the step that starts the action.
				return bCanceled && CanceledIn != StartedIn;
			}
			if (bCanceled)
			{
				return true;  // No target.
			}
			// A charging turn and a move stopped only by Protect report none of the failures.
			return bFailureReported && !(bDamagingMove ? bHit : bChanged);
		}
	};
}

FBattleTurnHistory::FBattleTurnHistory(
	const TConstArrayView<FBattleEvent> InOrderedEvents,
	const FTurnId InTurnId)
	: OrderedEvents(InOrderedEvents)
	, CurrentTurn(InTurnId.GetValue())
{
}

bool FBattleTurnHistory::HasNoActionLeft(
	const TConstArrayView<FBattleLockedActionState> LockedActions,
	const FBattlerId BattlerId,
	const FTurnId EnteredActiveOnTurnId) const
{
	return (!EnteredActiveOnTurnId.IsValid() || EnteredActiveOnTurnId.GetValue() != CurrentTurn)
		&& !LockedActions.ContainsByPredicate(
			[BattlerId](const FBattleLockedActionState& Action)
			{
				return Action.Decision.GetActingBattlerId() == BattlerId
					&& !Action.bStarted && !Action.bFinished;
			});
}

bool FBattleTurnHistory::WasDamagedThisTurn(const FBattlerId BattlerId) const
{
	using namespace BattleTurnHistoryPrivate;
	for (int32 Index = OrderedEvents.Num() - 1; Index > 0; --Index)
	{
		const FBattleEvent& Event = OrderedEvents[Index];
		if (Event.GetTurnId().GetValue() < CurrentTurn || IsFieldChange(Event, BattlerId))
		{
			return false;
		}
		// Damage is published as a Damage event and then the HP change it caused. The HP a battler
		// pays for its Substitute has no Damage event, and a hit on a Substitute no HP change.
		const FBattleEvent& Previous = OrderedEvents[Index - 1];
		if (IsHPLoss(Event, BattlerId)
			&& Previous.GetType() == EBattleEventType::Damage
			&& Targets(Previous, BattlerId)
			&& !IsStruggleRecoil(Event, BattlerId))
		{
			return true;
		}
	}
	return false;
}

bool FBattleTurnHistory::WasHitThisTurn(const FBattlerId BattlerId, const FBattlerId SourceId) const
{
	return BattleTurnHistoryPrivate::FindLastHit(OrderedEvents, CurrentTurn, BattlerId,
		[SourceId](const FBattleEvent& Event) { return Event.GetSource().BattlerId == SourceId; })
		!= nullptr;
}

bool FBattleTurnHistory::WasHitByMoveThisTurn(const FBattlerId BattlerId) const
{
	return BattleTurnHistoryPrivate::FindLastHit(OrderedEvents, CurrentTurn, BattlerId,
		[](const FBattleEvent&) { return true; }) != nullptr;
}

bool FBattleTurnHistory::TryFindLastOpposingHit(
	const FBattlerId BattlerId,
	const EBattleMoveCategory Category,
	const FBattleDefinitionCatalog& Catalog,
	FBattleReceivedHit& OutHit) const
{
	using namespace BattleTurnHistoryPrivate;
	OutHit = FBattleReceivedHit();
	const FBattleEvent* Hit = FindLastHit(OrderedEvents, CurrentTurn, BattlerId,
		[BattlerId, Category, &Catalog](const FBattleEvent& Event)
		{
			const FBattleEventTarget* Victim = Event.GetTargets().FindByPredicate(
				[BattlerId](const FBattleEventTarget& Target) { return Target.BattlerId == BattlerId; });
			return Victim != nullptr
				&& Event.GetSource().ActiveSlotId.GetSide() != Victim->ActiveSlotId.GetSide()
				&& GetCategory(Event.GetSource().DefinitionId, Catalog) == Category;
		});
	if (Hit == nullptr)
	{
		return false;
	}
	OutHit.AttackerId = Hit->GetSource().BattlerId;
	OutHit.AttackerSlotId = Hit->GetSource().ActiveSlotId;
	OutHit.HPLost = static_cast<int32>(-Hit->GetNumericDelta().Get(0));
	return true;
}

bool FBattleTurnHistory::TryFindLastHitSlot(
	const FBattlerId BattlerId,
	const FMoveId& MoveId,
	FActiveSlotId& OutSlotId) const
{
	using namespace BattleTurnHistoryPrivate;
	OutSlotId = FActiveSlotId();
	for (int32 Index = OrderedEvents.Num() - 1; Index >= 0; --Index)
	{
		const FBattleEvent& Event = OrderedEvents[Index];
		if (IsFieldChange(Event, BattlerId))
		{
			return false;
		}
		if (Event.GetType() == EBattleEventType::Damage
			&& Event.GetHitIndex().IsSet()
			&& Event.GetSource().BattlerId == BattlerId
			&& Event.GetSource().DefinitionId == MoveId.GetDefinitionId()
			&& Event.GetTargets().Num() == 1)
		{
			OutSlotId = Event.GetTargets()[0].ActiveSlotId;
			return OutSlotId.IsValid();
		}
	}
	return false;
}

bool FBattleTurnHistory::DidLastActionFail(
	const FBattlerId BattlerId,
	const FBattleDefinitionCatalog& Catalog) const
{
	using namespace BattleTurnHistoryPrivate;
	int32 First = OrderedEvents.Num();
	while (First > 0
		&& OrderedEvents[First - 1].GetTurnId().GetValue() + 1 >= CurrentTurn
		&& !IsFieldChange(OrderedEvents[First - 1], BattlerId))
	{
		--First;
	}
	FFightActionRecord Record;
	for (int32 Index = First; Index < OrderedEvents.Num(); ++Index)
	{
		if (OrderedEvents[Index].GetTurnId().GetValue() >= CurrentTurn)
		{
			break;
		}
		Record.Read(OrderedEvents[Index], BattlerId, Catalog);
	}
	return Record.Failed();
}

bool FBattleTurnHistory::DidPartyMemberFaintLastTurn(const FTrainerId TrainerId) const
{
	for (int32 Index = OrderedEvents.Num() - 1; Index >= 0; --Index)
	{
		const FBattleEvent& Event = OrderedEvents[Index];
		const uint64 EventTurn = Event.GetTurnId().GetValue();
		if (EventTurn + 1 < CurrentTurn)
		{
			return false;
		}
		if (EventTurn + 1 == CurrentTurn
			&& Event.GetType() == EBattleEventType::Fainted
			&& Event.GetTargets().ContainsByPredicate(
				[TrainerId](const FBattleEventTarget& Target) { return Target.TrainerId == TrainerId; }))
		{
			return true;
		}
	}
	return false;
}

bool FBattleTurnHistory::HasStartedEarlierAction(
	const FBattlerId BattlerId,
	const FActionId CurrentActionId) const
{
	using namespace BattleTurnHistoryPrivate;
	for (int32 Index = OrderedEvents.Num() - 1; Index >= 0; --Index)
	{
		const FBattleEvent& Event = OrderedEvents[Index];
		if (IsFieldChange(Event, BattlerId))
		{
			return false;
		}
		if (Event.GetType() == EBattleEventType::ActionStarted
			&& Event.GetSource().BattlerId == BattlerId
			&& Event.GetActionId() != CurrentActionId)
		{
			return true;
		}
	}
	return false;
}

int32 FBattleTurnHistory::CountConsecutiveHitTurns(
	const FBattlerId BattlerId,
	const FMoveId& MoveId,
	const int32 Cap) const
{
	using namespace BattleTurnHistoryPrivate;
	int32 Count = 0;
	for (int32 Index = OrderedEvents.Num() - 1; Index >= 0 && Count < Cap; --Index)
	{
		const FBattleEvent& Event = OrderedEvents[Index];
		// Turns until the one whose hit is wanted next: 0 inside it, negative once it had none.
		const int64 TurnsAfterWanted = static_cast<int64>(Event.GetTurnId().GetValue())
			- (static_cast<int64>(CurrentTurn) - 1 - Count);
		if (TurnsAfterWanted < 0 || IsFieldChange(Event, BattlerId))
		{
			break;
		}
		if (TurnsAfterWanted == 0
			&& Event.GetType() == EBattleEventType::Damage
			&& Event.GetHitIndex().IsSet()
			&& Event.GetSource().BattlerId == BattlerId
			&& Event.GetSource().DefinitionId == MoveId.GetDefinitionId())
		{
			++Count;
		}
	}
	return Count;
}

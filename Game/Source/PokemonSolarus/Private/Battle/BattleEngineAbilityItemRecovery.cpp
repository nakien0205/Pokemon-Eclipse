#include "BattleEngineAbilityItemRecovery.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleItem.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineSwitchPipeline.h"
#include "BattleEngineTriggerRuntime.h"

namespace BattleEngineAbilityItemRecoveryPrivate
{
	using namespace BattleEngineCommonPrivate;
	using namespace BattleEngineEventsPrivate;
	using namespace BattleEngineSwitchPipelinePrivate;
	using namespace BattleEngineTriggerRuntimePrivate;

	/** One consumed item instance and the active battler it comes from. */
	struct FRecoverableItem
	{
		FBattleHeldItemInstanceId InstanceId;
		FItemId ItemId;
		FBattlerId SourceId;
	};

	bool TryDraw(
		FBattleEngineState& State,
		const uint32 InclusiveMaximum,
		const FDefinitionId& Purpose,
		const FResolutionId ResolutionId,
		uint32& OutResult)
	{
		FBattleRandomContext Context;
		Context.BattleId = State.Setup.GetBattleId();
		Context.TurnId = State.TurnId;
		Context.ResolutionId = ResolutionId;
		Context.RulePurpose = Purpose;
		FBattleRandomDraw Draw;
		if (!State.Random.IsValid()
			|| !State.Random->TryDrawUniform(0, InclusiveMaximum, Context, Draw))
		{
			return false;
		}
		OutResult = Draw.Result;
		return true;
	}

	TOptional<FRecoverableItem> FindHarvestBerry(
		FBattleEngineState& State,
		const FBattleBattlerState& Holder,
		const FActiveSlotId ActiveSlotId,
		const FResolutionId ResolutionId)
	{
		const FBattleHeldItemInstanceState* Consumed =
			State.HeldItemLedger.FindMostRecentlyConsumedBy(Holder.TrainerId, Holder.BattlerId);
		if (Consumed == nullptr
			|| !FBattleAbilityRules::CanHarvestRestore(
				Holder.AbilityId, Holder.bAbilitySuppressed, IsHeldItemActive(Holder),
				FBattleItemRules::IsBerry(Consumed->DefinitionItemId)))
		{
			return {};
		}
		const FRecoverableItem Berry{
			Consumed->InstanceId, Consumed->DefinitionItemId, Holder.BattlerId};
		const FConditionId SunId = FBattleFieldSideConditionRules::GetSunId();
		bool bSunEffective = false;
		if (State.Field.Weather.IsSet()
			&& State.Field.Weather.GetValue().ConditionId == SunId
			&& !TryIsFieldSideConditionActiveForPhase(
				State, SunId, TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeDamage, ActiveSlotId, bSunEffective))
		{
			return {};
		}
		uint32 Roll = 0;
		if (!bSunEffective
			&& (!TryDraw(State, FBattleAbilityRules::GetHarvestChanceDenominator() - 1,
					FBattleAbilityRules::GetHarvestRulePurpose(), ResolutionId, Roll)
				|| Roll != 0))
		{
			return {};
		}
		return Berry;
	}

	/** Items other active battlers consumed this turn and nobody has regained since. */
	TArray<FRecoverableItem> FindItemsConsumedThisTurn(
		const FBattleEngineState& State,
		const FBattlerId HolderId,
		const TArray<FBattleEvent>& PendingEvents)
	{
		TMap<FBattlerId, FDefinitionId> LastConsumed;
		const auto ReadEvent = [&State, &LastConsumed](const FBattleEvent& Event)
		{
			if (Event.GetTurnId() != State.TurnId || Event.GetCause() != EBattleEventCause::Item)
			{
				return;
			}
			if (Event.GetType() == EBattleEventType::ItemConsumed)
			{
				LastConsumed.Add(Event.GetSource().BattlerId, Event.GetSource().DefinitionId);
			}
			else if (Event.GetType() == EBattleEventType::ItemRestored
				|| (Event.GetType() == EBattleEventType::ItemTransferred
					&& Event.GetCauseActionKind() == EBattleActionKind::Residual))
			{
				LastConsumed.Remove(Event.GetSource().BattlerId);
			}
		};
		for (const FBattleEvent& Event : State.OrderedEvents)
		{
			ReadEvent(Event);
		}
		for (const FBattleEvent& Event : PendingEvents)
		{
			ReadEvent(Event);
		}

		TArray<FRecoverableItem> Items;
		for (const FBattleActivePositionState& Position : State.ActivePositions)
		{
			const FDefinitionId* ItemId = Position.bAvailable && Position.BattlerId != HolderId
				? LastConsumed.Find(Position.BattlerId)
				: nullptr;
			const FBattleBattlerState* Consumer = ItemId != nullptr
				? State.FindBattler(Position.BattlerId)
				: nullptr;
			const FBattleHeldItemInstanceState* Consumed = Consumer != nullptr
					&& Consumer->CurrentHP > 0 && !Consumer->bFainted
				? State.HeldItemLedger.FindMostRecentlyConsumedBy(
					Consumer->TrainerId, Consumer->BattlerId)
				: nullptr;
			if (Consumed != nullptr && Consumed->DefinitionItemId.GetDefinitionId() == *ItemId)
			{
				Items.Add({Consumed->InstanceId, Consumed->DefinitionItemId, Consumer->BattlerId});
			}
		}
		return Items;
	}

	TOptional<FRecoverableItem> FindPickupItem(
		FBattleEngineState& State,
		const FBattleBattlerState& Holder,
		const FResolutionId ResolutionId,
		const TArray<FBattleEvent>& PendingEvents)
	{
		if (!FBattleAbilityRules::CanPickupTake(
				Holder.AbilityId, Holder.bAbilitySuppressed, IsHeldItemActive(Holder)))
		{
			return {};
		}
		const TArray<FRecoverableItem> Items =
			FindItemsConsumedThisTurn(State, Holder.BattlerId, PendingEvents);
		uint32 Index = 0;
		if (Items.IsEmpty()
			|| (Items.Num() > 1
				&& !TryDraw(State, static_cast<uint32>(Items.Num() - 1),
					FBattleAbilityRules::GetPickupRulePurpose(), ResolutionId, Index)))
		{
			return {};
		}
		return Items[static_cast<int32>(Index)];
	}

	/** Moves the consumed instance into the holder's hands and registers its hooks. */
	bool TryGiveItem(
		FBattleEngineState& State,
		const FRecoverableItem& Item,
		FBattleBattlerState& Holder)
	{
		FBattleHeldItemOperationRequest Operation;
		Operation.Kind = EBattleHeldItemOperationKind::Restore;
		Operation.PrimaryInstanceId = Item.InstanceId;
		Operation.TargetHolderTrainerId = Holder.TrainerId;
		Operation.TargetHolderBattlerId = Holder.BattlerId;
		Operation.bSuppressed = State.Field.Rooms.ContainsByPredicate(
			[](const FBattleConditionState& Room)
			{
				return Room.ConditionId == FBattleFieldSideConditionRules::GetMagicRoomId();
			});
		FBattleHeldItemOperationFact Fact;
		EBattleHeldItemContractError Error = EBattleHeldItemContractError::None;
		if (!State.HeldItemLedger.TryApplyOperation(Operation, Fact, Error))
		{
			return false;
		}
		// The previous holder's record may still name the consumed instance.
		FBattleBattlerState* Consumer = State.FindMutableBattler(Item.SourceId);
		if (Consumer != nullptr && Consumer->BattlerId != Holder.BattlerId
			&& Consumer->HeldItem.InstanceId == Item.InstanceId)
		{
			const FItemId OriginalItemId = Consumer->HeldItem.OriginalItemId;
			Consumer->HeldItem = FBattleHeldItemState();
			Consumer->HeldItem.OriginalItemId = OriginalItemId;
		}
		Holder.HeldItem.InstanceId = Fact.PrimaryAfter.InstanceId;
		Holder.HeldItem.CurrentItemId = Fact.PrimaryAfter.CurrentItemId;
		Holder.HeldItem.bConsumed = Fact.PrimaryAfter.bConsumed;
		Holder.HeldItem.bSuppressed = Fact.PrimaryAfter.bSuppressed;
		Holder.HeldItem.bRevealed = Fact.PrimaryAfter.bRevealed;
		Holder.HeldItem.bTemporarilyRemoved = Fact.PrimaryAfter.bTemporarilyRemoved;
		Holder.HeldItem.ChoiceLockedMoveId = FMoveId();

		FBattleTriggerSourceDefinition Definition;
		FBattleTriggerSubject Subject;
		bool bFirstPublicReveal = false;
		EBattleAbilityItemHookError HookError = EBattleAbilityItemHookError::None;
		return FBattleTriggerSourceDefinition::TryCreateItem(Item.ItemId, Definition)
			&& FBattleTriggerSubject::TryCreateBattler(Holder.BattlerId, Subject)
			&& State.AbilityItemRevealTracker.TryRecordPublicReveal(
				Definition, Subject, bFirstPublicReveal, HookError)
			&& TryRegisterItemTriggers(State, Holder.BattlerId);
	}

	/** ItemRestored for the holder's own Berry, ItemTransferred from another battler. */
	FBattleEvent MakeGainEvent(
		FBattleEngineState& State,
		const FRecoverableItem& Item,
		const FBattleEventTarget& HolderTarget,
		const FResolutionId ResolutionId)
	{
		const bool bOwnItem = Item.SourceId == HolderTarget.BattlerId;
		const FBattleActivePositionState* SourceActive = FindActiveForBattler(State, Item.SourceId);
		check(SourceActive != nullptr);
		FBattleEventSpec Spec;
		Spec.EventOrdinal = State.NextEventOrdinal;
		Spec.BattleId = State.Setup.GetBattleId();
		Spec.TurnId = State.TurnId;
		Spec.ResolutionId = ResolutionId;
		Spec.Type = bOwnItem ? EBattleEventType::ItemRestored : EBattleEventType::ItemTransferred;
		Spec.Cause = EBattleEventCause::Item;
		Spec.CauseActionKind = EBattleActionKind::Residual;
		Spec.Source.TrainerId = SourceActive->TrainerId;
		Spec.Source.BattlerId = SourceActive->BattlerId;
		Spec.Source.ActiveSlotId = SourceActive->ActiveSlotId;
		Spec.Source.DefinitionId = Item.ItemId.GetDefinitionId();
		Spec.Targets.Add(HolderTarget);
		Spec.NumericBefore = bOwnItem ? 0 : 1;
		Spec.NumericAfter = 1;
		Spec.NumericDelta = bOwnItem ? 1 : 0;
		Spec.Visibility.Level = EBattleVisibilityLevel::Public;
		Spec.Visibility.bRevealSourceDefinition = true;
		FBattleEvent Event;
		const bool bCreated = FBattleEvent::TryCreate(Spec, Event);
		check(bCreated);
		++State.NextEventOrdinal;
		return Event;
	}
}

void BattleEngineAbilityItemRecovery::Resolve(
	FBattleEngineState& State,
	const FBattleTriggerEffectRequest& Request,
	FBattleBattlerState& Holder,
	const FBattleActivePositionState& Active,
	const FResolutionId ResolutionId,
	TArray<FBattleEvent>& Events)
{
	using namespace BattleEngineAbilityItemRecoveryPrivate;
	const TOptional<FRecoverableItem> Item =
		Holder.AbilityId == FBattleAbilityRules::GetHarvestId()
			? FindHarvestBerry(State, Holder, Active.ActiveSlotId, ResolutionId)
			: FindPickupItem(State, Holder, ResolutionId, Events);
	if (!Item.IsSet())
	{
		return;
	}
	TOptional<FBattleAbilityItemActivationFact> Fact;
	const bool bRecorded = TryRecordAbilityActivation(
		State, Request, EBattleAbilityItemActivationOutcome::Applied, Fact);
	check(bRecorded && Fact.IsSet());
	const bool bGiven = TryGiveItem(State, Item.GetValue(), Holder);
	check(bGiven);

	FBattleEventTarget Target;
	Target.TrainerId = Holder.TrainerId;
	Target.BattlerId = Holder.BattlerId;
	Target.ActiveSlotId = Active.ActiveSlotId;
	Events.Add(MakeAbilityActivationEvent(
		State, ResolutionId, FActionId(), EBattleActionKind::Residual,
		Request, Fact.GetValue(), &Target));
	Events.Add(MakeGainEvent(State, Item.GetValue(), Target, ResolutionId));
	const bool bItemResolved = TryResolveImmediateHeldItem(
		State, Holder.BattlerId, ResolutionId, FActionId(), EBattleActionKind::Residual, Events);
	check(bItemResolved);
}

#pragma once

#include "Battle/BattleAbility.h"
#include "Battle/BattleTransform.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineStatusAbilityUpdate.h"
#include "BattleEngineTriggerRuntime.h"

/**
 * Imposter (Gen VII): on entry the holder transforms into the opponent directly opposite. It tries
 * once per entry; with nobody to copy there, the holder keeps its own form.
 */
namespace BattleEngineAbilityImposter
{
	/** The living battler facing one active position: Left faces Left, and Right faces Right. */
	template <typename TState>
	const FBattleActivePositionState* FindOppositeBattler(
		const TState& State,
		const FActiveSlotId& OwnerSlotId)
	{
		FActiveSlotId OppositeSlotId;
		if (!FActiveSlotId::TryCreate(
				OwnerSlotId.GetSide() == EBattleSide::Player
					? EBattleSide::Opponent
					: EBattleSide::Player,
				OwnerSlotId.GetPosition(),
				OppositeSlotId))
		{
			return nullptr;
		}
		const FBattleActivePositionState* Opposite = State.FindActivePosition(OppositeSlotId);
		const FBattleBattlerState* Battler = Opposite != nullptr && Opposite->bAvailable
			? State.FindBattler(Opposite->BattlerId)
			: nullptr;
		return Battler != nullptr && Battler->CurrentHP > 0 && !Battler->bFainted
				&& !Battler->bCaptured && !Battler->bRemoved
			? Opposite
			: nullptr;
	}

	template <typename TState>
	void AppendTransformedEvent(
		TState& State,
		const FBattleActivePositionState& OwnerActive,
		const FBattleEventTarget& Copied,
		const FResolutionId ResolutionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		FBattleEventSpec Spec;
		Spec.EventOrdinal = State.NextEventOrdinal;
		Spec.BattleId = State.Setup.GetBattleId();
		Spec.TurnId = State.TurnId;
		Spec.ResolutionId = ResolutionId;
		Spec.Type = EBattleEventType::Transformed;
		Spec.Cause = EBattleEventCause::Rule;
		Spec.CauseActionKind = ActionKind;
		Spec.Source.TrainerId = OwnerActive.TrainerId;
		Spec.Source.BattlerId = OwnerActive.BattlerId;
		Spec.Source.ActiveSlotId = OwnerActive.ActiveSlotId;
		Spec.Source.DefinitionId = FBattleAbilityRules::GetImposterId().GetDefinitionId();
		Spec.Targets.Add(Copied);
		Spec.Visibility.Level = EBattleVisibilityLevel::Public;
		Spec.Visibility.bRevealSourceDefinition = true;
		FBattleEvent Event;
		const bool bCreated = FBattleEvent::TryCreate(Spec, Event);
		check(bCreated);
		++State.NextEventOrdinal;
		Events.Add(MoveTemp(Event));
	}

	/**
	 * Resolves one dispatched Imposter entry for its active, living owner. bOutAbilityChanged tells
	 * the caller to resolve the owner's entry again, because the copied Ability enters now.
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
		bool& bOutAbilityChanged)
	{
		using namespace BattleEngineTriggerRuntimePrivate;
		bOutAbilityChanged = false;
		const FBattleActivePositionState* Opposite =
			FindOppositeBattler(State, OwnerActive.ActiveSlotId);
		const FBattleBattlerState* Copied = Opposite != nullptr
			? State.FindBattler(Opposite->BattlerId)
			: nullptr;
		const bool bApplies = !Owner.bAbilitySuppressed && Copied != nullptr
			&& FBattleTransformRules::CanTransform(Owner, *Copied);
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
		Target.TrainerId = Opposite->TrainerId;
		Target.BattlerId = Opposite->BattlerId;
		Target.ActiveSlotId = Opposite->ActiveSlotId;
		Events.Add(BattleEngineEventsPrivate::MakeAbilityActivationEvent(
			State, ResolutionId, FActionId(), ActionKind, Request, Fact.GetValue(), &Target));

		const FAbilityId ImposterId = Owner.AbilityId;
		bOutAbilityChanged = Copied->AbilityId != ImposterId;
		if ((bOutAbilityChanged && !TryCleanupAbilityTriggers(
				State, ImposterId, Owner.BattlerId, EBattleTriggerCleanupReason::Removal))
			|| !FBattleTransformRules::TryApplyForm(
				State.Catalog, *Copied, State.NextConditionCreationOrdinal, Owner))
		{
			return false;
		}
		const FConditionId LaserFocusId = FBattleVolatileRules::GetLaserFocusId();
		if (HasVolatile(Owner, LaserFocusId))
		{
			if (!TryCleanupVolatileTriggers(
					State, LaserFocusId, Owner.BattlerId, EBattleTriggerCleanupReason::Removal))
			{
				return false;
			}
			Owner.Volatiles.RemoveAll(
				[&LaserFocusId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == LaserFocusId;
				});
		}
		if (HasVolatile(*Copied, LaserFocusId))
		{
			FBattleTriggerSubject LaserOwner;
			FBattleVolatileTriggerRegistrationFacts LaserFacts;
			LaserFacts.VolatileId = LaserFocusId;
			LaserFacts.PayloadId = LaserFocusId.GetDefinitionId();
			LaserFacts.RemainingTurns = FBattleVolatileRules::GetLaserFocusDuration();
			LaserFacts.Layers = 1;
			EBattleTriggerError LaserError = EBattleTriggerError::None;
			if (!TryMakeBattlerTriggerSubject(Owner.BattlerId, LaserOwner))
			{
				return false;
			}
			LaserFacts.Owner = LaserOwner;
			LaserFacts.Source = LaserOwner;
			if (!FBattleVolatileRules::TryRegisterTriggers(
					State.TriggerFramework, LaserFacts, LaserError))
			{
				return false;
			}
			DrainTriggerOutputs(State);
			FBattleConditionState CopiedLaser;
			CopiedLaser.ConditionId = LaserFocusId;
			CopiedLaser.RemainingTurns = FBattleVolatileRules::GetLaserFocusDuration();
			CopiedLaser.LayerCount = 1;
			CopiedLaser.CreationOrdinal = State.NextConditionCreationOrdinal++;
			CopiedLaser.SourceBattlerId = Owner.BattlerId;
			Owner.Volatiles.Add(MoveTemp(CopiedLaser));
		}
		AppendTransformedEvent(State, OwnerActive, Target, ResolutionId, ActionKind, Events);
		return !bOutAbilityChanged
			|| (TryRegisterAbilityTriggers(State, Owner.BattlerId)
				&& BattleEngineStatusAbilityUpdate::TryCureBeforeItemOrAction(
					State, Owner.BattlerId, EBattleTriggerPhase::SwitchIn,
					ResolutionId, FActionId(), ActionKind, Events));
	}
}

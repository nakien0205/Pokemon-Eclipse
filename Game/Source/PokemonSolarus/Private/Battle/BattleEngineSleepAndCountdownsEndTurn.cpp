#include "BattleEngineSleepAndCountdownsEndTurn.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleFaintOutcomeResolver.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineSwitchPipeline.h"
#include "BattleEngineTriggerRuntime.h"
#include "BattleSleepAndCountdowns.h"
#include "BattleWeatherSuppression.h"

namespace BattleEngineSleepAndCountdownsEndTurnPrivate
{
	using namespace BattleEngineCommonPrivate;
	using namespace BattleEngineEventsPrivate;
	using namespace BattleEngineSwitchPipelinePrivate;
	using namespace BattleEngineTriggerRuntimePrivate;

	void RemoveVolatileWithCleanup(
		FBattleEngineState& State,
		FBattleBattlerState& Battler,
		const FConditionId& VolatileId)
	{
		const bool bCleaned = TryCleanupVolatileTriggers(
			State, VolatileId, Battler.BattlerId, EBattleTriggerCleanupReason::Removal);
		check(bCleaned);
		Battler.Volatiles.RemoveAll(
			[&VolatileId](const FBattleConditionState& Candidate)
			{
				return Candidate.ConditionId == VolatileId;
			});
	}

	FBattleEvent MakeConditionStatusEvent(
		FBattleEngineState& State,
		const FResolutionId ResolutionId,
		const FBattleBattlerState& Battler,
		const FBattleActivePositionState& Active,
		const FConditionId& SourceConditionId,
		const FConditionId& AffectedConditionId,
		const bool bGained)
	{
		FBattleEventSource Source;
		Source.TrainerId = Battler.TrainerId;
		Source.BattlerId = Battler.BattlerId;
		Source.ActiveSlotId = Active.ActiveSlotId;
		Source.DefinitionId = SourceConditionId.GetDefinitionId();

		FBattleEventTarget Target;
		Target.TrainerId = Battler.TrainerId;
		Target.BattlerId = Battler.BattlerId;
		Target.ActiveSlotId = Active.ActiveSlotId;

		FBattleEventSpec Spec;
		Spec.EventOrdinal = State.NextEventOrdinal++;
		Spec.BattleId = State.Setup.GetBattleId();
		Spec.TurnId = State.TurnId;
		Spec.ResolutionId = ResolutionId;
		Spec.Type = EBattleEventType::StatusChanged;
		Spec.Cause = EBattleEventCause::Rule;
		Spec.CauseActionKind = EBattleActionKind::Residual;
		Spec.Source = Source;
		Spec.Targets.Add(Target);
		Spec.AffectedConditionId = AffectedConditionId;
		Spec.NumericBefore = bGained ? 0 : 1;
		Spec.NumericAfter = bGained ? 1 : 0;
		Spec.NumericDelta = bGained ? 1 : -1;
		Spec.Visibility.Level = EBattleVisibilityLevel::Public;

		FBattleEvent Event;
		const bool bCreated = FBattleEvent::TryCreate(Spec, Event);
		check(bCreated);
		return Event;
	}

	bool IsActiveLiving(const FBattleBattlerState* Battler)
	{
		return Battler != nullptr
			&& Battler->CurrentHP > 0
			&& !Battler->bFainted
			&& !Battler->bCaptured
			&& !Battler->bRemoved;
	}
}

void BattleEngineSleepAndCountdownsEndTurn::ResolveYawn(
	FBattleEngineState& State,
	FBattleBattlerState& Battler,
	const FBattleActivePositionState& Active,
	FBattleConditionState& Condition,
	const FResolutionId ResolutionId,
	TArray<FBattleEvent>& Events)
{
	using namespace BattleEngineSleepAndCountdownsEndTurnPrivate;
	const int32 NextTurns = Condition.RemainingTurns.Get(1) - 1;
	if (NextTurns > 0)
	{
		Condition.RemainingTurns = NextTurns;
		return;
	}

	const FConditionId YawnId = FBattleVolatileRules::GetYawnId();
	const FBattlerId SourceBattlerId = Condition.SourceBattlerId;
	RemoveVolatileWithCleanup(State, Battler, YawnId);
	Events.Add(MakeConditionStatusEvent(
		State, ResolutionId, Battler, Active, YawnId, YawnId, false));

	if (Battler.MajorStatusId.IsValid()
		|| BattleSleepAndCountdowns::IsUproarActive(State.ActivePositions, State.Battlers))
	{
		return;
	}

	const FConditionId SleepId = FBattleMajorStatusRules::GetSleepId();
	bool bGrounded = false;
	if (!TryResolveGrounded(State, Battler, bGrounded))
	{
		return;
	}
	if (State.Field.Terrain.IsSet())
	{
		const FConditionId TerrainId = State.Field.Terrain.GetValue().ConditionId;
		bool bTerrainActive = false;
		if (TryIsFieldSideConditionActiveForPhase(
				State, TerrainId, TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeHit, Active.ActiveSlotId, bTerrainActive)
			&& bTerrainActive
			&& FBattleFieldSideConditionRules::ShouldTerrainPreventMajorStatus(
				TerrainId, SleepId, bGrounded))
		{
			return;
		}
	}

	const FBattleBattlerState* SourceBattler = State.FindBattler(SourceBattlerId);
	const FBattleTrainerState* SourceTrainer = SourceBattler != nullptr
		? State.FindTrainer(SourceBattler->TrainerId) : nullptr;
	const bool bFromOpponent = SourceTrainer == nullptr
		|| SourceTrainer->Side != Active.ActiveSlotId.GetSide();
	bool bSafeguardActive = false;
	if (TryIsFieldSideConditionActiveForPhase(
			State, FBattleFieldSideConditionRules::GetSafeguardId(),
			Active.ActiveSlotId.GetSide(),
			EBattleTriggerPhase::BeforeHit, Active.ActiveSlotId, bSafeguardActive)
		&& FBattleFieldSideConditionRules::ShouldSafeguardPrevent(
			bSafeguardActive, bFromOpponent, false))
	{
		return;
	}

	bool bSunEffective = false;
	if (State.Field.Weather.IsSet()
		&& State.Field.Weather.GetValue().ConditionId == FBattleFieldSideConditionRules::GetSunId()
		&& !BattleWeatherSuppression::IsActive(State.ActivePositions, State.Battlers))
	{
		TryIsFieldSideConditionActiveForPhase(
			State, FBattleFieldSideConditionRules::GetSunId(),
			TOptional<EBattleSide>(), EBattleTriggerPhase::BeforeHit,
			Active.ActiveSlotId, bSunEffective);
	}
	if (FBattleAbilityRules::ShouldPreventMajorStatusByAbility(
			Battler.AbilityId, SleepId, Battler.bAbilitySuppressed, false)
		|| FBattleAbilityRules::ShouldLeafGuardPreventMajorStatus(
			Battler.AbilityId, Battler.bAbilitySuppressed, false, bSunEffective))
	{
		FBattleEventTarget Target;
		Target.TrainerId = Battler.TrainerId;
		Target.BattlerId = Battler.BattlerId;
		Target.ActiveSlotId = Active.ActiveSlotId;
		TryAppendAbilityActivationForPhase(
			State, Battler.BattlerId, EBattleTriggerPhase::AfterHit,
			EBattleAbilityItemActivationOutcome::Applied, ResolutionId,
			FActionId(), EBattleActionKind::Residual, Events, &Target);
		return;
	}

	if (!State.Random.IsValid())
	{
		return;
	}
	FBattleRandomContext Context;
	Context.BattleId = State.Setup.GetBattleId();
	Context.TurnId = State.TurnId;
	Context.ResolutionId = ResolutionId;
	Context.RulePurpose = FBattleMajorStatusRules::GetSleepDurationPurpose();
	FBattleSleepDurationResult Duration;
	FBattleTriggerSubject Owner;
	EBattleTriggerError TriggerError = EBattleTriggerError::None;
	if (!FBattleMajorStatusRules::TryRollSleepDuration(Context, *State.Random, Duration)
		|| !FBattleTriggerSubject::TryCreateBattler(Battler.BattlerId, Owner)
		|| !FBattleMajorStatusRules::TryRegisterTriggers(
			State.TriggerFramework, SleepId, Owner, Duration.Turns, TriggerError))
	{
		return;
	}
	DrainTriggerOutputs(State);
	Battler.MajorStatusId = SleepId;
	Events.Add(MakeConditionStatusEvent(
		State, ResolutionId, Battler, Active, YawnId, SleepId, true));
	const bool bImmediateResolved = TryResolveImmediateHeldItem(
		State, Battler.BattlerId, ResolutionId, FActionId(),
		EBattleActionKind::Residual, Events);
	check(bImmediateResolved);
}

void BattleEngineSleepAndCountdownsEndTurn::ResolvePerishSongTick(
	FBattleEngineState& State,
	FBattleBattlerState& Battler,
	FBattleConditionState& Condition,
	TArray<FBattlerId>& OutFaintBattlers)
{
	using namespace BattleEngineSleepAndCountdownsEndTurnPrivate;
	const int32 NextTurns = Condition.RemainingTurns.Get(1) - 1;
	if (NextTurns > 0)
	{
		Condition.RemainingTurns = NextTurns;
		return;
	}
	RemoveVolatileWithCleanup(State, Battler, FBattleVolatileRules::GetPerishSongId());
	OutFaintBattlers.AddUnique(Battler.BattlerId);
}

void BattleEngineSleepAndCountdownsEndTurn::FlushPerishSongFaints(
	FBattleEngineState& State,
	TArray<FBattlerId>& InOutFaintBattlers,
	const FResolutionId ResolutionId,
	TArray<FBattleEvent>& Events)
{
	using namespace BattleEngineSleepAndCountdownsEndTurnPrivate;
	if (InOutFaintBattlers.IsEmpty() || State.Phase == EBattlePhase::Terminal)
	{
		InOutFaintBattlers.Reset();
		return;
	}

	const FConditionId PerishSongId = FBattleVolatileRules::GetPerishSongId();
	FBattleEffectExecutionResult EffectResult;
	EffectResult.bValid = true;
	TMap<FBattlerId, FConditionId> PendingStatuses;
	TMap<FBattlerId, TArray<FConditionId>> PendingVolatiles;
	FBattleEventSource LastSource;

	for (const FBattlerId BattlerId : InOutFaintBattlers)
	{
		FBattleBattlerState* Battler = State.FindMutableBattler(BattlerId);
		const FBattleActivePositionState* Active = Battler != nullptr
			? FindActiveForBattler(State, BattlerId) : nullptr;
		if (!IsActiveLiving(Battler) || Active == nullptr)
		{
			continue;
		}
		const int32 PreviousHP = Battler->CurrentHP;
		Battler->CurrentHP = 0;
		Battler->bFainted = true;
		Battler->bFaintTransitionPending = true;

		FBattleEventSource Source;
		Source.TrainerId = Battler->TrainerId;
		Source.BattlerId = Battler->BattlerId;
		Source.ActiveSlotId = Active->ActiveSlotId;
		Source.DefinitionId = PerishSongId.GetDefinitionId();
		LastSource = Source;

		FBattleEventTarget Target;
		Target.TrainerId = Battler->TrainerId;
		Target.BattlerId = Battler->BattlerId;
		Target.ActiveSlotId = Active->ActiveSlotId;

		Events.Add(MakeResidualMutationEvent(
			State, ResolutionId, EBattleEventType::HPChanged,
			Source, Target, PreviousHP, 0, -PreviousHP));

		FBattleEffectExecutionEvent& Record = EffectResult.Events.AddDefaulted_GetRef();
		Record.Type = EBattleEventType::HPChanged;
		Record.Cause = EBattleEventCause::Rule;
		Record.Outcome = EBattleEffectExecutionOutcome::Applied;
		Record.Targets.Add(Target);
		Record.NumericBefore = PreviousHP;
		Record.NumericAfter = 0;
		Record.NumericDelta = -PreviousHP;

		if (FBattleMajorStatusRules::IsCanonical(Battler->MajorStatusId))
		{
			PendingStatuses.Add(BattlerId, Battler->MajorStatusId);
		}
		TArray<FConditionId>& VolIds = PendingVolatiles.FindOrAdd(BattlerId);
		for (const FBattleConditionState& Cond : Battler->Volatiles)
		{
			if (FBattleVolatileRules::IsCanonical(Cond.ConditionId))
			{
				VolIds.Add(Cond.ConditionId);
			}
		}
		Battler->LastMoveId = FMoveId();
		const bool bSourceCleaned = TryCleanupSourceDependentVolatiles(
			State, BattlerId, EBattleTriggerCleanupReason::Removal);
		check(bSourceCleaned);
	}
	InOutFaintBattlers.Reset();

	if (EffectResult.Events.IsEmpty())
	{
		return;
	}

	FBattleFaintOutcomeResolution FaintResolution;
	const bool bResolved = FBattleFaintOutcomeResolver::TryResolveAction(
		EffectResult, EBattleTargetClass::Field, ResolutionId, State, FaintResolution);
	check(bResolved);

	for (const FBattleFaintTransitionRecord& Removal : FaintResolution.Removals)
	{
		FBattleBattlerState* RemovedBattler = State.FindMutableBattler(Removal.Target.BattlerId);
		if (RemovedBattler == nullptr)
		{
			continue;
		}
		const bool bAbilityCleaned = TryCleanupAbilityTriggers(
			State, RemovedBattler->AbilityId, RemovedBattler->BattlerId,
			EBattleTriggerCleanupReason::Faint);
		const bool bItemCleaned = TryCleanupItemTriggers(
			State, RemovedBattler->HeldItem.CurrentItemId, RemovedBattler->BattlerId,
			EBattleTriggerCleanupReason::Faint);
		check(bAbilityCleaned && bItemCleaned);
		RemovedBattler->ResetFieldForm();
		RemovedBattler->EnteredActiveOnTurnId = FTurnId();
		if (const FConditionId* StatusId = PendingStatuses.Find(Removal.Target.BattlerId))
		{
			const bool bCleaned = TryCleanupMajorStatusTriggers(
				State, *StatusId, Removal.Target.BattlerId,
				EBattleTriggerCleanupReason::Faint);
			check(bCleaned);
		}
		if (const TArray<FConditionId>* VolIds = PendingVolatiles.Find(Removal.Target.BattlerId))
		{
			for (const FConditionId& VolId : *VolIds)
			{
				const bool bCleaned = TryCleanupVolatileTriggers(
					State, VolId, Removal.Target.BattlerId,
					EBattleTriggerCleanupReason::Faint);
				check(bCleaned);
			}
		}
	}

	for (const FBattleFaintTransitionRecord& Faint : FaintResolution.Faints)
	{
		FBattleEventSource FaintSource = LastSource;
		FaintSource.TrainerId = Faint.Target.TrainerId;
		FaintSource.BattlerId = Faint.Target.BattlerId;
		FaintSource.ActiveSlotId = Faint.Target.ActiveSlotId;
		Events.Add(MakeTargetedActionlessEvent(
			State, ResolutionId, EBattleEventType::Fainted,
			EBattleEventCause::Rule, EBattleActionKind::Residual,
			FaintSource, Faint.Target));
	}
	for (const FBattleFaintTransitionRecord& Removal : FaintResolution.Removals)
	{
		FBattleEventSource RemSource = LastSource;
		RemSource.TrainerId = Removal.Target.TrainerId;
		RemSource.BattlerId = Removal.Target.BattlerId;
		RemSource.ActiveSlotId = Removal.Target.ActiveSlotId;
		Events.Add(MakeTargetedActionlessEvent(
			State, ResolutionId, EBattleEventType::LeftActiveSlot,
			EBattleEventCause::Rule, EBattleActionKind::Residual,
			RemSource, Removal.Target));
		Events.Add(MakeTargetedActionlessEvent(
			State, ResolutionId, EBattleEventType::Removed,
			EBattleEventCause::Rule, EBattleActionKind::Residual,
			RemSource, Removal.Target));
		if (Removal.Target.ActiveSlotId.GetSide() == EBattleSide::Opponent)
		{
			FBattleEvent Checkpoint = MakeTargetedActionlessEvent(
				State, ResolutionId, EBattleEventType::OpponentRemovalCheckpoint,
				EBattleEventCause::Rule, EBattleActionKind::Residual,
				RemSource, Removal.Target);
			State.AvailableOpponentRemovalCheckpoints.Add(Checkpoint.GetEventOrdinal());
			Events.Add(MoveTemp(Checkpoint));
		}
	}
	if (FaintResolution.bBattleEnded)
	{
		AppendPartnerTeamVictoryRecoveryEvent(
			State, ResolutionId, FActionId(), EBattleActionKind::Residual,
			LastSource, FaintResolution, Events);
		Events.Add(MakeEvent(
			State, ResolutionId, FActionId(), EBattleEventType::BattleEnded,
			EBattleEventCause::Outcome, EBattleActionKind::Residual,
			FaintResolution.OutcomeCause, LastSource));
	}
}

void BattleEngineSleepAndCountdownsEndTurn::ResolveUproar(
	FBattleEngineState& State,
	FBattleBattlerState& Battler,
	FBattleConditionState& Condition,
	const FResolutionId ResolutionId,
	TArray<FBattleEvent>& Events)
{
	using namespace BattleEngineSleepAndCountdownsEndTurnPrivate;
	const FConditionId UproarId = FBattleVolatileRules::GetUproarId();
	const FBattleActivePositionState* Active = FindActiveForBattler(State, Battler.BattlerId);
	if (Condition.LayerCount == 0)
	{
		RemoveVolatileWithCleanup(State, Battler, UproarId);
		if (Active != nullptr)
		{
			Events.Add(MakeConditionStatusEvent(
				State, ResolutionId, Battler, *Active, UproarId, UproarId, false));
		}
		return;
	}

	const int32 NextTurns = Condition.RemainingTurns.Get(1) - 1;
	if (NextTurns <= 0)
	{
		RemoveVolatileWithCleanup(State, Battler, UproarId);
		if (Active != nullptr)
		{
			Events.Add(MakeConditionStatusEvent(
				State, ResolutionId, Battler, *Active, UproarId, UproarId, false));
		}
		return;
	}
	Condition.RemainingTurns = NextTurns;
	Condition.LayerCount = 0;

	const FConditionId SleepId = FBattleMajorStatusRules::GetSleepId();
	for (const FBattleActivePositionState& Position : State.ActivePositions)
	{
		if (!Position.bAvailable || !Position.BattlerId.IsValid())
		{
			continue;
		}
		FBattleBattlerState* Other = State.FindMutableBattler(Position.BattlerId);
		if (!IsActiveLiving(Other) || Other->MajorStatusId != SleepId)
		{
			continue;
		}
		const bool bSleepCleaned = TryCleanupMajorStatusTriggers(
			State, SleepId, Other->BattlerId, EBattleTriggerCleanupReason::Removal);
		const bool bNightmareCleaned = TryClearNightmareOnWake(State, *Other);
		check(bSleepCleaned && bNightmareCleaned);
		Other->MajorStatusId = FConditionId();
		Events.Add(MakeConditionStatusEvent(
			State, ResolutionId, *Other, Position, UproarId, SleepId, false));
	}
}

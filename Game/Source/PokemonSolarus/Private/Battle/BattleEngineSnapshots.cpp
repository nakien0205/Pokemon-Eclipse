#include "Battle/BattleEngine.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleBagItem.h"
#include "Battle/BattleCapture.h"
#include "Battle/BattleEffectExecutor.h"
#include "BattleEntryHazardPrevention.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleFaintOutcomeResolver.h"
#include "Battle/BattleItem.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"
#include "Battle/BattleStatCalculator.h"
#include "Battle/BattleSwitching.h"
#include "Battle/BattleVolatile.h"
#include "Battle/BattleWildFlow.h"
#include "BattleEffectiveTypes.h"
#include "BattleEngineCheckpointState.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineQueueBoundary.h"
#include "BattleEngineSwitchPipeline.h"
#include "BattleEngineTriggerRuntime.h"
#include "BattleForcedGrounding.h"
#include "BattleHitControl.h"
#include "BattleMoveEffectiveness.h"
#include "BattleResolutionCommit.h"
#include "BattleSleepAndCountdowns.h"
#include "BattleStockpile.h"
#include "Math/NumericLimits.h"

namespace BattleEngineSnapshotsPrivate
{
	using namespace BattleEngineCheckpointStatePrivate;
	using namespace BattleEngineCommonPrivate;
	using namespace BattleEngineEventsPrivate;
	using namespace BattleEngineQueueBoundaryPrivate;
	using namespace BattleEngineSwitchPipelinePrivate;
	using namespace BattleEngineTriggerRuntimePrivate;

	bool IsEventVisibleToTrainer(
		const FBattleEngineState& State,
		const FBattleEventVisibility& Visibility,
		const FTrainerId ObserverTrainerId)
	{
		if (Visibility.Level == EBattleVisibilityLevel::Public)
		{
			return true;
		}
		if (Visibility.Level == EBattleVisibilityLevel::OwningTrainer)
		{
			return Visibility.OwningTrainerId == ObserverTrainerId;
		}
		if (Visibility.Level == EBattleVisibilityLevel::OwningSide && Visibility.bHasOwningSide)
		{
			const FBattleTrainerState* Observer = State.FindTrainer(ObserverTrainerId);
			return Observer != nullptr && Observer->Side == Visibility.OwningSide;
		}
		return false;
	}

	bool IsDefinitionKnown(
		const FBattleEngineState& State,
		const FTrainerId ObserverTrainerId,
		const FBattlerId SubjectBattlerId,
		const EBattleKnowledgeKind Kind,
		const FDefinitionId& DefinitionId)
	{
		const FBattleBattlerState* Subject = State.FindBattler(SubjectBattlerId);
		if (Subject != nullptr && Subject->TrainerId == ObserverTrainerId)
		{
			return true;
		}
		if (State.Setup.GetKnowledgeFacts().ContainsByPredicate(
			[ObserverTrainerId, SubjectBattlerId, Kind, &DefinitionId](const FBattleKnowledgeFact& Fact)
			{
				return Fact.ObserverTrainerId == ObserverTrainerId
					&& Fact.Visibility != EBattleVisibilityLevel::CoreOnly
					&& Fact.SubjectBattlerId == SubjectBattlerId
					&& Fact.Kind == Kind
					&& Fact.DefinitionId == DefinitionId;
			}))
		{
			return true;
		}
		if (Kind == EBattleKnowledgeKind::SpeciesFormKnown
			&& State.Setup.GetKnowledgeFacts().ContainsByPredicate(
				[ObserverTrainerId, Kind, &DefinitionId](const FBattleKnowledgeFact& Fact)
				{
					return Fact.ObserverTrainerId == ObserverTrainerId
						&& Fact.Visibility != EBattleVisibilityLevel::CoreOnly
						&& Fact.Kind == Kind
						&& Fact.DefinitionId == DefinitionId;
				}))
		{
			return true;
		}

		if (Kind == EBattleKnowledgeKind::SpeciesFormKnown)
		{
			return false;
		}

		return State.OrderedEvents.ContainsByPredicate(
			[&State, ObserverTrainerId, SubjectBattlerId, Kind, &DefinitionId](const FBattleEvent& Event)
			{
				const bool bMatchingDefinitionFamily =
					(Kind == EBattleKnowledgeKind::MoveRevealed
						&& Event.GetCause() == EBattleEventCause::Move)
					|| (Kind == EBattleKnowledgeKind::ItemRevealed
						&& Event.GetCause() == EBattleEventCause::Item)
					|| (Kind == EBattleKnowledgeKind::AbilityRevealed
						&& Event.GetCause() == EBattleEventCause::Rule);
				return Event.GetVisibility().bRevealSourceDefinition
					&& bMatchingDefinitionFamily
					&& Event.GetSource().BattlerId == SubjectBattlerId
					&& Event.GetSource().DefinitionId == DefinitionId
					&& IsEventVisibleToTrainer(State, Event.GetVisibility(), ObserverTrainerId);
			});
	}

	FBattleObservedCondition ProjectCondition(const FBattleConditionState& Condition)
	{
		FBattleObservedCondition Projection;
		Projection.ConditionId = Condition.ConditionId;
		Projection.RemainingTurns = Condition.RemainingTurns;
		Projection.LayerCount = Condition.LayerCount;
		Projection.CreationOrdinal = Condition.CreationOrdinal;
		Projection.SourceBattlerId = Condition.SourceBattlerId;
		return Projection;
	}

	EBattleEffectivenessKnowledge ToKnowledge(const FBattleTypeEffectiveness& Effectiveness)
	{
		if (Effectiveness.IsImmune())
		{
			return EBattleEffectivenessKnowledge::Immune;
		}
		if (Effectiveness.Numerator == Effectiveness.Denominator)
		{
			return EBattleEffectivenessKnowledge::Neutral;
		}
		return Effectiveness.Numerator < Effectiveness.Denominator
			? EBattleEffectivenessKnowledge::NotVeryEffective
			: EBattleEffectivenessKnowledge::SuperEffective;
	}

	bool IsActiveSpeciesKnownForEffectiveness(
		const FBattleEngineState& State,
		const FTrainerId ObserverTrainerId,
		const FBattleBattlerState& ActiveTarget)
	{
		const FBattleTrainerState* Observer = State.FindTrainer(ObserverTrainerId);
		// The current Enemy AI can identify the species already on the field. This
		// grants no knowledge of a submitted Switch or an inactive party member.
		// A transformation is public, so everyone knows the copied form.
		return ActiveTarget.IsTransformed()
			|| (Observer != nullptr
				&& Observer->Role == EBattleTrainerRole::Opponent
				&& Observer->Controller == EBattleDecisionController::EnemyAI)
			|| IsDefinitionKnown(
				State,
				ObserverTrainerId,
				ActiveTarget.BattlerId,
				EBattleKnowledgeKind::SpeciesFormKnown,
				ActiveTarget.SpeciesFormId.GetDefinitionId());
	}

	EBattleEffectivenessKnowledge CalculateEffectivenessKnowledge(
		const FBattleEngineState& State,
		const FTrainerId ObserverTrainerId,
		const FMoveId MoveId,
		const FActiveSlotId TargetSlotId)
	{
		if (MoveId == FBattleBuiltInMoveDefinitions::GetStruggleMoveId())
		{
			const FBattleActivePositionState* Position = State.FindActivePosition(TargetSlotId);
			const FBattleBattlerState* Target = Position != nullptr
				? State.FindBattler(Position->BattlerId)
				: nullptr;
			return Target != nullptr
				&& IsActiveSpeciesKnownForEffectiveness(
					State,
					ObserverTrainerId,
					*Target)
				? EBattleEffectivenessKnowledge::Neutral
				: EBattleEffectivenessKnowledge::Unknown;
		}

		const FBattleMoveDefinition* Move = State.Catalog.FindMove(MoveId);
		if (Move == nullptr)
		{
			return EBattleEffectivenessKnowledge::Unknown;
		}
		if (Move->Category == EBattleMoveCategory::Status)
		{
			return EBattleEffectivenessKnowledge::NotApplicable;
		}

		const FBattleActivePositionState* Position = State.FindActivePosition(TargetSlotId);
		const FBattleBattlerState* Target = Position != nullptr ? State.FindBattler(Position->BattlerId) : nullptr;
		if (Target == nullptr
			|| !IsActiveSpeciesKnownForEffectiveness(
				State,
				ObserverTrainerId,
				*Target))
		{
			return EBattleEffectivenessKnowledge::Unknown;
		}

		const FBattleSpeciesFormDefinition* Species = State.Catalog.FindSpeciesForm(Target->SpeciesFormId);
		if (Species == nullptr)
		{
			return EBattleEffectivenessKnowledge::Unknown;
		}

		FBattleTypeEffectiveness Effectiveness;
		BattleMoveEffectiveness::FFacts Facts;
		const FBattleEffectiveTypes Types = FBattleEffectiveTypes::Resolve(*Species, *Target);
		Facts.PrimaryType = Types.PrimaryType;
		Facts.SecondaryType = Types.SecondaryType;
		Facts.bIgnoresGhostPart = BattleHitControl::IgnoresGhostImmunity(*Target, Move->Type);
		Facts.bIgnoresDarkPart = BattleHitControl::IgnoresDarkImmunity(*Target, Move->Type);
		Facts.bForcedToGround = BattleForcedGrounding::IsForcedToGround(*Target, State.Field);
		Facts.bVolatileMakesAirborne = BattleHitControl::HasAirborneVolatile(*Target);
		const bool bFound = BattleMoveEffectiveness::TryResolve(
			State.Catalog.GetTypeChart(), *Move, Facts, Effectiveness);
		return bFound ? ToKnowledge(Effectiveness) : EBattleEffectivenessKnowledge::Unknown;
	}

	EBattleEffectivenessKnowledge SummarizeEffectiveness(
		const TArray<EBattleEffectivenessKnowledge>& Values)
	{
		if (Values.IsEmpty())
		{
			return EBattleEffectivenessKnowledge::Unknown;
		}
		for (int32 Index = 1; Index < Values.Num(); ++Index)
		{
			if (Values[Index] != Values[0])
			{
				return EBattleEffectivenessKnowledge::Varies;
			}
		}
		return Values[0];
	}
}

using namespace BattleEngineSnapshotsPrivate;

FBattleSnapshot FBattleEngine::BuildSnapshot(const FTrainerId* ObserverTrainerId) const
{
	FBattleSnapshot Snapshot;
	if (!State.IsValid())
	{
		return Snapshot;
	}

	const bool bFiltered = ObserverTrainerId != nullptr;
	const FBattleTrainerState* Observer = bFiltered ? State->FindTrainer(*ObserverTrainerId) : nullptr;
	if (bFiltered && Observer == nullptr)
	{
		return Snapshot;
	}

	Snapshot.bValid = true;
	Snapshot.StateVersion = State->StateVersion;
	Snapshot.BattleId = State->Setup.GetBattleId();
	Snapshot.TurnId = State->TurnId;
	Snapshot.EncounterKind = State->CompiledEncounterPolicies.GetEncounterKind();
	Snapshot.Format = State->CompiledEncounterPolicies.GetFormat();
	Snapshot.Phase = State->Phase;
	Snapshot.Outcome = State->Outcome;
	Snapshot.OutcomeCause = State->OutcomeCause;
	Snapshot.SettingsReference = State->Setup.GetSettingsReference();
	Snapshot.CatalogReference = State->Setup.GetCatalogReference();
	Snapshot.EscapeAttemptCount = State->EscapeAttemptCount;
	Snapshot.bReinforcementSucceeded = State->bReinforcementSucceeded;
	const FBattleTrainerEncounterPolicy* ObserverPolicy = bFiltered
		? FindTrainerEncounterPolicy(*State, Observer->TrainerId)
		: nullptr;
	Snapshot.bCaptureStateVisible = !bFiltered
		|| (ObserverPolicy != nullptr
			&& ObserverPolicy->Role == EBattleTrainerRole::Player);
	if (Snapshot.bCaptureStateVisible)
	{
		Snapshot.CaptureCapacity = State->CaptureCapacity;
		Snapshot.CaptureProgression = State->Setup.GetCaptureProgression();
		Snapshot.PendingCaptures = State->PendingCaptures;
	}
	if (!bFiltered)
	{
		Snapshot.ConfiguredReinforcementBattlerId =
			State->Setup.GetConfiguredReinforcementBattlerId();
	}
	Snapshot.bObserverFiltered = bFiltered;
	if (bFiltered)
	{
		Snapshot.ObserverTrainerId = *ObserverTrainerId;
	}
	else
	{
		Snapshot.Trainers = State->BuildTrainerProjection();
		Snapshot.PartyEntries = State->BuildPartyProjection();
		Snapshot.ActiveAssignments = State->BuildActiveProjection();
		for (const FBattleBattlerState& Battler : State->Battlers)
		{
			const FBattleTrainerEncounterPolicy* TrainerPolicy =
				FindTrainerEncounterPolicy(*State, Battler.TrainerId);
			if (TrainerPolicy == nullptr
				|| !TrainerPolicy->bPartnerOwnsSeparatePartyAndBag)
			{
				continue;
			}
			FBattlePersistentProgressionEligibilityFact& Fact =
				Snapshot.PersistentProgressionEligibilityFacts.AddDefaulted_GetRef();
			Fact.TrainerId = Battler.TrainerId;
			Fact.BattlerId = Battler.BattlerId;
			Fact.SourcePokemonId = Battler.SourcePokemonId;
			Fact.bExperienceEligible = false;
			Fact.bEffortValueEligible = false;
			Fact.Restriction = EBattlePersistentProgressionRestriction::NpcPartner;
			check(Fact.IsValid());
		}
	}

	for (const FBattleTrainerState& Trainer : State->Trainers)
	{
		FBattleObservedTrainer Projection;
		Projection.TrainerId = Trainer.TrainerId;
		Projection.Side = Trainer.Side;
		Projection.Role = Trainer.Role;
		Projection.Controller = Trainer.Controller;
		Projection.bBagVisible = !bFiltered || Trainer.TrainerId == *ObserverTrainerId;
		if (Projection.bBagVisible)
		{
			Projection.Bag = Trainer.Bag;
		}
		Snapshot.ObservedTrainers.Add(MoveTemp(Projection));
	}

	for (const FBattleActivePositionState& Position : State->ActivePositions)
	{
		Snapshot.ObservedActiveSlots.Add(
			{Position.ActiveSlotId, Position.bAvailable, Position.TrainerId, Position.BattlerId});
	}

	for (const FBattleBattlerState& Battler : State->Battlers)
	{
		const bool bOwned = bFiltered && Battler.TrainerId == *ObserverTrainerId;
		const bool bActive = FindActiveForBattler(*State, Battler.BattlerId) != nullptr;
		if (bFiltered && !bOwned && !bActive)
		{
			continue;
		}

		FBattleObservedBattler Projection;
		Projection.TrainerId = Battler.TrainerId;
		Projection.BattlerId = Battler.BattlerId;
		Projection.bPartySlotVisible = !bFiltered || bOwned;
		if (Projection.bPartySlotVisible)
		{
			Projection.PartySlotId = Battler.PartySlotId;
		}
		Projection.SpeciesFormId = Battler.SpeciesFormId;
		Projection.OwnSpeciesFormId = Battler.GetOwnSpeciesFormId();
		Projection.Level = Battler.Level;
		Projection.CurrentHP = Battler.CurrentHP;
		Projection.MaxHP = Battler.PermanentStats.MaxHP;
		Projection.bFainted = Battler.bFainted;
		Projection.MajorStatusId = Battler.MajorStatusId;
		Projection.StatStages = Battler.Stages;
		Projection.StockpileLayers = FBattleStockpileRules::GetLayers(Battler);
		Projection.bVolatileMakesAirborne = BattleHitControl::HasAirborneVolatile(Battler);
		Projection.bHasForesight = BattleHitControl::HasForesight(Battler);
		Projection.bHasMiracleEye = BattleHitControl::HasMiracleEye(Battler);
		const FBattleSpeciesFormDefinition* Species =
			State->Catalog.FindSpeciesForm(Battler.SpeciesFormId);
		if (Species != nullptr
			&& (!bFiltered || bOwned
				|| IsActiveSpeciesKnownForEffectiveness(*State, *ObserverTrainerId, Battler)))
		{
			const FBattleEffectiveTypes Types = FBattleEffectiveTypes::Resolve(*Species, Battler);
			Projection.CurrentTypes = FBattleObservedTypes{Types.PrimaryType, Types.SecondaryType};
			Projection.bForcedToGround = BattleForcedGrounding::IsForcedToGround(Battler, State->Field);
		}

		Projection.bAbilityKnown = !bFiltered
			|| bOwned
			|| IsDefinitionKnown(
				*State,
				*ObserverTrainerId,
				Battler.BattlerId,
				EBattleKnowledgeKind::AbilityRevealed,
				Battler.AbilityId.GetDefinitionId());
		if (Projection.bAbilityKnown)
		{
			Projection.AbilityId = Battler.AbilityId;
		}

		const bool bHeldItemPresent = IsHeldItemActive(Battler);
		const bool bHeldItemDefinitionKnown = bFiltered
			&& (Battler.HeldItem.bRevealed
				|| (Battler.HeldItem.CurrentItemId.IsValid()
					&& IsDefinitionKnown(
						*State,
						*ObserverTrainerId,
						Battler.BattlerId,
						EBattleKnowledgeKind::ItemRevealed,
						Battler.HeldItem.CurrentItemId.GetDefinitionId())));
		Projection.bHeldItemKnown = !bFiltered
			|| bOwned
			|| bHeldItemDefinitionKnown;
		if (Projection.bHeldItemKnown)
		{
			Projection.HeldItemId = bHeldItemPresent
				? Battler.HeldItem.CurrentItemId
				: FItemId();
		}

		for (const FBattleMoveSlotState& Move : Battler.Moves)
		{
			const bool bMoveKnown = !bFiltered
				|| bOwned
				|| IsDefinitionKnown(
					*State,
					*ObserverTrainerId,
					Battler.BattlerId,
					EBattleKnowledgeKind::MoveRevealed,
					Move.MoveId.GetDefinitionId());
			if (!bMoveKnown)
			{
				continue;
			}
			FBattleObservedMove MoveProjection;
			MoveProjection.SlotIndex = Move.SlotIndex;
			MoveProjection.MoveId = Move.MoveId;
			MoveProjection.bPPVisible = !bFiltered || bOwned;
			if (MoveProjection.bPPVisible)
			{
				MoveProjection.CurrentPP = Move.CurrentPP;
				MoveProjection.MaxPP = Move.MaxPP;
			}
			Projection.Moves.Add(MoveProjection);
		}
		Snapshot.ObservedBattlers.Add(MoveTemp(Projection));
	}

	if (State->Field.Weather.IsSet())
	{
		Snapshot.Weather = ProjectCondition(State->Field.Weather.GetValue());
	}
	if (State->Field.Terrain.IsSet())
	{
		Snapshot.Terrain = ProjectCondition(State->Field.Terrain.GetValue());
	}
	for (const FBattleConditionState& Room : State->Field.Rooms)
	{
		Snapshot.Rooms.Add(ProjectCondition(Room));
	}
	for (const FBattleConditionState& Effect : State->Field.Effects)
	{
		Snapshot.FieldEffects.Add(ProjectCondition(Effect));
	}
	for (const FBattleSideState& Side : State->Sides)
	{
		FBattleObservedSide SideProjection;
		SideProjection.Side = Side.Side;
		for (const FBattleConditionState& Condition : Side.Conditions)
		{
			SideProjection.Conditions.Add(ProjectCondition(Condition));
		}
		for (const FBattleConditionState& Hazard : Side.Hazards)
		{
			SideProjection.Hazards.Add(ProjectCondition(Hazard));
		}
		Snapshot.ObservedSides.Add(MoveTemp(SideProjection));
	}

	if (!bFiltered
		|| (!State->PendingDecisionRequests.IsEmpty()
			&& State->PendingDecisionRequests[0].GetDecisionOwnerTrainerId() == *ObserverTrainerId))
	{
		Snapshot.PendingDecisionRequests = State->PendingDecisionRequests;
		if (!Snapshot.PendingDecisionRequests.IsEmpty())
		{
			Snapshot.PendingDecision = Snapshot.PendingDecisionRequests[0];
		}
	}
	if (Snapshot.PendingDecisionRequests.IsEmpty()
		&& State->PendingDecision.IsSet()
		&& (!bFiltered
			|| State->PendingDecision.GetValue().GetDecisionOwnerTrainerId() == *ObserverTrainerId))
	{
		Snapshot.PendingDecision = State->PendingDecision;
		Snapshot.PendingDecisionRequests.Add(State->PendingDecision.GetValue());
	}

	for (const FBattleDecision& Decision : State->AcceptedSelections)
	{
		bool bVisible = !bFiltered || Decision.GetDecisionOwnerTrainerId() == *ObserverTrainerId;
		if (bFiltered && !bVisible && Observer->Role == EBattleTrainerRole::Partner)
		{
			const FBattleTrainerState* DecisionTrainer = State->FindTrainer(Decision.GetDecisionOwnerTrainerId());
			bVisible = DecisionTrainer != nullptr
				&& DecisionTrainer->Role == EBattleTrainerRole::Player
				&& DecisionTrainer->Side == Observer->Side;
		}
		if (bVisible)
		{
			Snapshot.VisibleSelections.Add(Decision);
		}
	}

	if (bFiltered)
	{
		const TArray<FBattleTargetPositionFacts> TargetPositions =
			BuildBattleEngineTargetPositions(*State);
		for (const FBattleDecisionRequest& Request : Snapshot.PendingDecisionRequests)
		{
			if (Request.GetRequestKind()
				== EBattleDecisionRequestKind::MandatoryReplacement)
			{
				// Replacement requests are actorless by contract and expose no move facts.
				continue;
			}
			const FBattleBattlerState* ActingBattler = State->FindBattler(Request.GetActingBattlerId());
			if (ActingBattler == nullptr)
			{
				Snapshot.bValid = false;
				Snapshot.SelectionError.Code = EBattleSelectionErrorCode::ContradictoryMoveData;
				Snapshot.SelectionError.TrainerId = Request.GetDecisionOwnerTrainerId();
				Snapshot.SelectionError.BattlerId = Request.GetActingBattlerId();
				Snapshot.SelectionError.ActiveSlotId = Request.GetActingSlotId();
				Snapshot.SelectionError.RequestStateVersion = Request.GetStateVersion();
				Snapshot.SelectionError.Diagnostic = TEXT("The acting battler is absent from battle state.");
				return Snapshot;
			}

			if (Request.GetRequestKind() == EBattleDecisionRequestKind::PivotSwitch
				|| Request.GetRequestKind() == EBattleDecisionRequestKind::ShiftResponse)
			{
				// The owner retains the switch request and actor projection above.
				// Pivot and Shift responses select a reserve or decline, not a move.
				continue;
			}
			const FMoveId StruggleMoveId = FBattleBuiltInMoveDefinitions::GetStruggleMoveId();
			const bool bStruggleRequested = Request.GetLegalMoveIds().Contains(StruggleMoveId);
			TArray<FBattleMoveSlotState> AssignedMoves = ActingBattler->Moves;
			AssignedMoves.Sort([](const FBattleMoveSlotState& Left, const FBattleMoveSlotState& Right)
			{
				return Left.SlotIndex < Right.SlotIndex;
			});

			TArray<FMoveId> ProjectedMoveIds;
			auto InvalidateMoveData = [&](const EBattleSelectionErrorCode Code,
				const FMoveId MoveId,
				const int32 SlotIndex,
				const TCHAR* Diagnostic)
			{
				Snapshot.bValid = false;
				Snapshot.SelectionError.Code = Code;
				Snapshot.SelectionError.MoveId = MoveId;
				Snapshot.SelectionError.TrainerId = Request.GetDecisionOwnerTrainerId();
				Snapshot.SelectionError.BattlerId = Request.GetActingBattlerId();
				Snapshot.SelectionError.ActiveSlotId = Request.GetActingSlotId();
				Snapshot.SelectionError.SlotIndex = SlotIndex;
				Snapshot.SelectionError.RequestStateVersion = Request.GetStateVersion();
				Snapshot.SelectionError.Diagnostic = Diagnostic;
			};

			auto ProjectMove = [&](const FMoveId MoveId, const int32 SlotIndex) -> bool
			{
				const bool bLegal = Request.GetLegalMoveIds().Contains(MoveId);
				const bool bAutomatic = Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId);
				const bool bUnavailable = Request.GetUnavailableOptions().ContainsByPredicate(
					[MoveId](const FBattleUnavailableDecisionOption& Option)
					{
						return Option.Kind == EBattleDecisionOptionKind::Move
							&& Option.MoveId == MoveId;
					});
				if (!bLegal && !bUnavailable)
				{
					InvalidateMoveData(
						EBattleSelectionErrorCode::ContradictoryMoveData,
						MoveId,
						SlotIndex,
						TEXT("An assigned move is neither legal nor represented as unavailable."));
					return false;
				}

				const FBattleMoveDefinition* Move = MoveId == StruggleMoveId
					? &FBattleBuiltInMoveDefinitions::GetStruggle()
					: State->Catalog.FindMove(MoveId);
				if (Move == nullptr)
				{
					InvalidateMoveData(
						EBattleSelectionErrorCode::MissingMoveDefinition,
						MoveId,
						SlotIndex,
						TEXT("An assigned move has no definition in the current catalog."));
					return false;
				}

				const FBattleSpeciesFormDefinition* ActingSpecies =
					State->Catalog.FindSpeciesForm(ActingBattler->SpeciesFormId);
				const EBattleTargetClass EffectiveTargetClass = ActingSpecies != nullptr
					? BattleSleepAndCountdowns::ResolveMoveTargetClass(
						*Move, FBattleEffectiveTypes::Resolve(*ActingSpecies, *ActingBattler))
					: Move->TargetClass;

				TArray<FActiveSlotId> TargetSlotIds;
				bool bTargetProjectionSucceeded = true;
				bool bHadResolvedTarget = false;
				if (bLegal && !bAutomatic)
				{
					for (const FBattleMoveTargetOption& Pair : Request.GetLegalMoveTargets())
					{
						if (Pair.MoveId == MoveId)
						{
							TargetSlotIds.Add(Pair.ActiveSlotId);
						}
					}
					bHadResolvedTarget = !TargetSlotIds.IsEmpty();
				}
				else
				{
					FBattleTargetSelectionSpec SelectionSpec;
					SelectionSpec.TargetClass = EffectiveTargetClass;
					SelectionSpec.UserSlotId = Request.GetActingSlotId();
					SelectionSpec.UserBattlerId = Request.GetActingBattlerId();
					SelectionSpec.Positions = TargetPositions;

					FBattleTargetSelectionResult SelectionResult;
					EBattleTargetingError TargetingError = EBattleTargetingError::None;
					bTargetProjectionSucceeded = FBattleTargetResolver::TryBuildSelection(
						SelectionSpec,
						SelectionResult,
						TargetingError);
					if (bTargetProjectionSucceeded)
					{
						if (bAutomatic)
						{
							bHadResolvedTarget = !SelectionResult.AutomaticTargets.IsEmpty();
							for (const FBattleResolvedTarget& Target : SelectionResult.AutomaticTargets)
							{
								if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
								{
									TargetSlotIds.Add(Target.GetBattler().ActiveSlotId);
								}
							}
						}
						else
						{
							bHadResolvedTarget = SelectionResult.bHasLegalTarget;
							for (const FBattleBattlerTarget& Target : SelectionResult.BattlerCandidates)
							{
								TargetSlotIds.Add(Target.ActiveSlotId);
							}
						}
					}
				}

				const bool bDeterministicAutomatic = bAutomatic
					&& EffectiveTargetClass != EBattleTargetClass::RandomLegalOpponent;
				if (bLegal
					&& (!bTargetProjectionSucceeded
						|| (!bHadResolvedTarget
							&& (!bAutomatic || bDeterministicAutomatic))))
				{
					InvalidateMoveData(
						EBattleSelectionErrorCode::ContradictoryMoveData,
						MoveId,
						SlotIndex,
						TEXT("A legal move has no valid target projection."));
					return false;
				}

				TArray<EBattleEffectivenessKnowledge> TargetValues;
				if (bTargetProjectionSucceeded)
				{
					for (const FActiveSlotId TargetSlotId : TargetSlotIds)
					{
						const EBattleEffectivenessKnowledge Value = CalculateEffectivenessKnowledge(
							*State,
							*ObserverTrainerId,
							MoveId,
							TargetSlotId);
						TargetValues.Add(Value);
						Snapshot.TargetEffectivenessKnowledge.Add({MoveId, TargetSlotId, Value});
					}
				}

				const EBattleEffectivenessKnowledge Summary = Move->Category == EBattleMoveCategory::Status
					? EBattleEffectivenessKnowledge::NotApplicable
					: (!bLegal && (!bTargetProjectionSucceeded || TargetValues.IsEmpty())
						? EBattleEffectivenessKnowledge::Unknown
						: SummarizeEffectiveness(TargetValues));
				Snapshot.MoveEffectivenessKnowledge.Add({MoveId, Summary});
				ProjectedMoveIds.Add(MoveId);
				return true;
			};

			if (bStruggleRequested)
			{
				if (!ProjectMove(StruggleMoveId, INDEX_NONE))
				{
					return Snapshot;
				}
			}
			else
			{
				for (const FBattleMoveSlotState& AssignedMove : AssignedMoves)
				{
					if (!ProjectMove(AssignedMove.MoveId, AssignedMove.SlotIndex))
					{
						return Snapshot;
					}
				}
			}

			for (const FMoveId LegalMoveId : Request.GetLegalMoveIds())
			{
				if (!ProjectedMoveIds.Contains(LegalMoveId))
				{
					InvalidateMoveData(
						EBattleSelectionErrorCode::ContradictoryMoveData,
						LegalMoveId,
						INDEX_NONE,
						TEXT("A legal move is not present in the acting battler's authored slots."));
					return Snapshot;
				}
			}
		}
	}
	return Snapshot;
}

FBattleSnapshot FBattleEngine::GetSnapshot() const
{
	return BuildSnapshot(nullptr);
}

FBattleSnapshot FBattleEngine::GetSnapshotForObserver(const FTrainerId ObserverTrainerId) const
{
	return BuildSnapshot(&ObserverTrainerId);
}

const FBattleCompiledEncounterPolicies& FBattleEngine::GetCompiledEncounterPolicies() const
{
	check(State.IsValid());
	return State->CompiledEncounterPolicies;
}

TOptional<FBattleDecisionRequest> FBattleEngine::GetPendingDecision() const
{
	return State.IsValid() ? State->PendingDecision : TOptional<FBattleDecisionRequest>();
}

TArray<FBattleDecisionRequest> FBattleEngine::GetPendingDecisionRequests() const
{
	return State.IsValid() ? State->PendingDecisionRequests : TArray<FBattleDecisionRequest>();
}

TArray<FBattleLockedAction> FBattleEngine::GetLockedActions() const
{
	TArray<FBattleLockedAction> Actions;
	if (!State.IsValid())
	{
		return Actions;
	}

	Actions.Reserve(State->LockedActions.Num());
	for (const FBattleLockedActionState& StateAction : State->LockedActions)
	{
		FBattleLockedAction Action;
		Action.ActionId = StateAction.ActionId;
		Action.QueueOrdinal = StateAction.QueueOrdinal;
		Action.Decision = StateAction.Decision;
		Action.OrderKey = StateAction.OrderKey;
		Action.TargetClass = StateAction.TargetClass;
		Action.SelectedTargetBattlerId = StateAction.SelectedTargetBattlerId;
		Action.TargetResolution = StateAction.TargetResolution;
		Actions.Add(MoveTemp(Action));
	}
	return Actions;
}

TOptional<FBattleLockedAction> FBattleEngine::GetCurrentLockedAction() const
{
	if (!State.IsValid()
		|| !State->LockedActions.IsValidIndex(State->CurrentLockedActionIndex))
	{
		return TOptional<FBattleLockedAction>();
	}

	const FBattleLockedActionState& StateAction = State->LockedActions[State->CurrentLockedActionIndex];
	if (!StateAction.bStarted || StateAction.bFinished)
	{
		return TOptional<FBattleLockedAction>();
	}

	FBattleLockedAction Action;
	Action.ActionId = StateAction.ActionId;
	Action.QueueOrdinal = StateAction.QueueOrdinal;
	Action.Decision = StateAction.Decision;
	Action.OrderKey = StateAction.OrderKey;
	Action.TargetClass = StateAction.TargetClass;
	Action.SelectedTargetBattlerId = StateAction.SelectedTargetBattlerId;
	Action.TargetResolution = StateAction.TargetResolution;
	return Action;
}

const FBattlePartyEntrySetup* FBattleSnapshot::FindBattler(const FBattlerId BattlerId) const
{
	return PartyEntries.FindByPredicate(
		[BattlerId](const FBattlePartyEntrySetup& Entry)
		{
			return Entry.BattlerId == BattlerId;
		});
}

const FBattleObservedBattler* FBattleSnapshot::FindObservedBattler(const FBattlerId BattlerId) const
{
	return ObservedBattlers.FindByPredicate(
		[BattlerId](const FBattleObservedBattler& Entry)
		{
			return Entry.BattlerId == BattlerId;
		});
}

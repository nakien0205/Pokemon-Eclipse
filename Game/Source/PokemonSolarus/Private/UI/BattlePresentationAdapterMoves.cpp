#include "UI/BattlePresentationAdapter.h"

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleMoveDisplayResolver.h"
#include "Battle/BattleSnapshot.h"
#include "UI/BattleMoveSelectorState.h"

#define LOCTEXT_NAMESPACE "BattlePresentationAdapterMoves"

namespace
{
	constexpr int32 PresentationSelectorCapacity = 4;

	void SetError(
		FBattleSelectionError& OutError,
		const EBattleSelectionErrorCode Code,
		const TCHAR* Diagnostic,
		const FMoveId MoveId = FMoveId(),
		const int32 SlotIndex = INDEX_NONE)
	{
		OutError.Reset();
		OutError.Code = Code;
		OutError.MoveId = MoveId;
		OutError.SlotIndex = SlotIndex;
		OutError.Diagnostic = Diagnostic;
	}

	bool AreReferencesEqual(
		const FBattleSnapshotReference& Left,
		const FBattleSnapshotReference& Right)
	{
		return Left.IsValid()
			&& Right.IsValid()
			&& Left.SnapshotId == Right.SnapshotId
			&& Left.SchemaVersion == Right.SchemaVersion;
	}

	bool TryMapType(
		const EPokemonType Type,
		EBattleMoveDisplayType& OutType)
	{
		switch (Type)
		{
		case EPokemonType::Normal: OutType = EBattleMoveDisplayType::Normal; return true;
		case EPokemonType::Fire: OutType = EBattleMoveDisplayType::Fire; return true;
		case EPokemonType::Water: OutType = EBattleMoveDisplayType::Water; return true;
		case EPokemonType::Electric: OutType = EBattleMoveDisplayType::Electric; return true;
		case EPokemonType::Grass: OutType = EBattleMoveDisplayType::Grass; return true;
		case EPokemonType::Ice: OutType = EBattleMoveDisplayType::Ice; return true;
		case EPokemonType::Fighting: OutType = EBattleMoveDisplayType::Fighting; return true;
		case EPokemonType::Poison: OutType = EBattleMoveDisplayType::Poison; return true;
		case EPokemonType::Ground: OutType = EBattleMoveDisplayType::Ground; return true;
		case EPokemonType::Flying: OutType = EBattleMoveDisplayType::Flying; return true;
		case EPokemonType::Psychic: OutType = EBattleMoveDisplayType::Psychic; return true;
		case EPokemonType::Bug: OutType = EBattleMoveDisplayType::Bug; return true;
		case EPokemonType::Rock: OutType = EBattleMoveDisplayType::Rock; return true;
		case EPokemonType::Ghost: OutType = EBattleMoveDisplayType::Ghost; return true;
		case EPokemonType::Dragon: OutType = EBattleMoveDisplayType::Dragon; return true;
		case EPokemonType::Dark: OutType = EBattleMoveDisplayType::Dark; return true;
		case EPokemonType::Steel: OutType = EBattleMoveDisplayType::Steel; return true;
		case EPokemonType::Fairy: OutType = EBattleMoveDisplayType::Fairy; return true;
		default: OutType = EBattleMoveDisplayType::None; return false;
		}
	}

	bool TryMapCategory(
		const EBattleMoveCategory Category,
		EBattleMoveDisplayCategory& OutCategory)
	{
		switch (Category)
		{
		case EBattleMoveCategory::Physical:
			OutCategory = EBattleMoveDisplayCategory::Physical;
			return true;
		case EBattleMoveCategory::Special:
			OutCategory = EBattleMoveDisplayCategory::Special;
			return true;
		case EBattleMoveCategory::Status:
			OutCategory = EBattleMoveDisplayCategory::Status;
			return true;
		default:
			OutCategory = EBattleMoveDisplayCategory::None;
			return false;
		}
	}

	bool TryMapEffectiveness(
		const EBattleEffectivenessKnowledge Value,
		EBattleMoveDisplayEffectiveness& OutValue)
	{
		switch (Value)
		{
		case EBattleEffectivenessKnowledge::Unknown:
			OutValue = EBattleMoveDisplayEffectiveness::Unknown;
			return true;
		case EBattleEffectivenessKnowledge::NotApplicable:
			OutValue = EBattleMoveDisplayEffectiveness::NotApplicable;
			return true;
		case EBattleEffectivenessKnowledge::Neutral:
			OutValue = EBattleMoveDisplayEffectiveness::Neutral;
			return true;
		case EBattleEffectivenessKnowledge::NotVeryEffective:
			OutValue = EBattleMoveDisplayEffectiveness::NotVeryEffective;
			return true;
		case EBattleEffectivenessKnowledge::SuperEffective:
			OutValue = EBattleMoveDisplayEffectiveness::SuperEffective;
			return true;
		case EBattleEffectivenessKnowledge::Immune:
			OutValue = EBattleMoveDisplayEffectiveness::Immune;
			return true;
		case EBattleEffectivenessKnowledge::Varies:
			OutValue = EBattleMoveDisplayEffectiveness::Varies;
			return true;
		default:
			OutValue = EBattleMoveDisplayEffectiveness::Unknown;
			return false;
		}
	}

	bool TryMapMoveUnavailableReason(
		const EBattleOptionUnavailableReason Reason,
		EBattleMoveDisplayUnavailableReason& OutReason,
		FText& OutText)
	{
		OutReason = EBattleMoveDisplayUnavailableReason::None;
		OutText = FText::GetEmpty();
		switch (Reason)
		{
		case EBattleOptionUnavailableReason::NoPP:
			OutReason = EBattleMoveDisplayUnavailableReason::NoPP;
			OutText = LOCTEXT("MoveNoPP", "No moves can be used.");
			return true;
		case EBattleOptionUnavailableReason::NoLegalTarget:
			OutReason = EBattleMoveDisplayUnavailableReason::NoLegalTarget;
			OutText = LOCTEXT("MoveNoLegalTarget", "There is no target for a move.");
			return true;
		case EBattleOptionUnavailableReason::Taunted:
			OutReason = EBattleMoveDisplayUnavailableReason::Taunted;
			OutText = LOCTEXT("MoveTaunted", "This move can't be used after the taunt.");
			return true;
		case EBattleOptionUnavailableReason::Encored:
			OutReason = EBattleMoveDisplayUnavailableReason::Encored;
			OutText = LOCTEXT("MoveEncored", "This Pokémon can only use its encored move.");
			return true;
		case EBattleOptionUnavailableReason::Disabled:
			OutReason = EBattleMoveDisplayUnavailableReason::Disabled;
			OutText = LOCTEXT("MoveDisabled", "This move is disabled.");
			return true;
		case EBattleOptionUnavailableReason::ChoiceLocked:
			OutReason = EBattleMoveDisplayUnavailableReason::ChoiceLocked;
			OutText = LOCTEXT("MoveChoiceLocked", "The held item allows only one move.");
			return true;
		case EBattleOptionUnavailableReason::RampageLocked:
			OutReason = EBattleMoveDisplayUnavailableReason::RampageLocked;
			OutText = LOCTEXT("MoveRampageLocked", "This Pokémon is locked into its rampage.");
			return true;
		default:
			return false;
		}
	}

	/** A rampage lock marks every other option RampageLocked; its locked move stays legal at 0 PP. */
	bool IsRampageLockedRequest(const FBattleDecisionRequest& Request)
	{
		return Request.GetUnavailableOptions().ContainsByPredicate(
			[](const FBattleUnavailableDecisionOption& Option)
			{
				return Option.Reason == EBattleOptionUnavailableReason::RampageLocked;
			});
	}

	const FBattleUnavailableDecisionOption* FindUnavailableMove(
		const FBattleDecisionRequest& Request,
		const FMoveId MoveId,
		bool& bOutDuplicate)
	{
		const FBattleUnavailableDecisionOption* Match = nullptr;
		bOutDuplicate = false;
		for (const FBattleUnavailableDecisionOption& Option : Request.GetUnavailableOptions())
		{
			if (Option.Kind != EBattleDecisionOptionKind::Move
				|| Option.MoveId != MoveId)
			{
				continue;
			}
			if (Match != nullptr)
			{
				bOutDuplicate = true;
				return nullptr;
			}
			Match = &Option;
		}
		return Match;
	}

	const FBattleMoveEffectivenessKnowledge* FindEffectiveness(
		const FBattleSnapshot& Snapshot,
		const FMoveId MoveId,
		bool& bOutDuplicate)
	{
		const FBattleMoveEffectivenessKnowledge* Match = nullptr;
		bOutDuplicate = false;
		for (const FBattleMoveEffectivenessKnowledge& Knowledge :
			Snapshot.GetMoveEffectivenessKnowledge())
		{
			if (Knowledge.MoveId != MoveId)
			{
				continue;
			}
			if (Match != nullptr)
			{
				bOutDuplicate = true;
				return nullptr;
			}
			Match = &Knowledge;
		}
		return Match;
	}

	bool TryCreateBoundDecision(
		const FBattleDecisionRequest& Request,
		const FMoveId MoveId,
		FBattleDecision& OutDecision)
	{
		OutDecision = FBattleDecision();
		const bool bAutomatic =
			Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId);
		int32 MatchingTargetCount = 0;
		FActiveSlotId Target;
		for (const FBattleMoveTargetOption& Option : Request.GetLegalMoveTargets())
		{
			if (Option.MoveId == MoveId)
			{
				Target = Option.ActiveSlotId;
				++MatchingTargetCount;
			}
		}

		if (bAutomatic)
		{
			if (!FBattleDecision::TryCreateAutomaticallyTargetedFight(
					Request.GetStateVersion(),
					Request.GetDecisionOwnerTrainerId(),
					Request.GetActingBattlerId(),
					MoveId,
					OutDecision))
			{
				return false;
			}
		}
		else if (MatchingTargetCount != 1
			|| !Target.IsValid()
			|| !FBattleDecision::TryCreateFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MoveId,
				Target,
				OutDecision))
		{
			return false;
		}

		FBattleRejection Rejection;
		return Request.Allows(OutDecision, Rejection);
	}

	bool TryValidatePresentationContext(
		const FBattleSnapshot& Snapshot,
		const FBattleDecisionRequest& Request,
		const IBattleMoveDisplayResolver& Resolver,
		const FBattleObservedBattler*& OutBattler,
		FBattleSelectionError& OutError)
	{
		OutBattler = nullptr;
		if (!Snapshot.IsValid())
		{
			if (Snapshot.GetSelectionError().IsSet())
			{
				OutError = Snapshot.GetSelectionError();
			}
			else
			{
				SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("The observer snapshot is invalid."));
			}
			return false;
		}
		if (!Snapshot.IsObserverFiltered()
			|| Snapshot.GetObserverTrainerId() != Request.GetDecisionOwnerTrainerId()
			|| Snapshot.GetFormat() != EBattleFormat::Single
			|| Snapshot.GetPhase() != EBattlePhase::Selecting
			|| Snapshot.GetOutcome() != EBattleOutcome::InProgress
			|| !Request.IsValid()
			|| Request.GetRequestKind() != EBattleDecisionRequestKind::Action
			|| Request.GetStateVersion() != Snapshot.GetStateVersion())
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The selector request does not match the observer snapshot."));
			return false;
		}

		int32 MatchingRequestCount = 0;
		for (const FBattleDecisionRequest& Candidate : Snapshot.GetPendingDecisionRequests())
		{
			if (AreBattleDecisionRequestsExactlyEqual(Candidate, Request))
			{
				++MatchingRequestCount;
			}
		}
		if (MatchingRequestCount != 1
			|| !AreReferencesEqual(
				Snapshot.GetCatalogReference(), Resolver.GetCatalogReference()))
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The selector request or move resolver has a mismatched identity."));
			return false;
		}

		const FBattleObservedActiveSlot* ActiveSlot =
			Snapshot.GetObservedActiveSlots().FindByPredicate(
				[&Request](const FBattleObservedActiveSlot& Candidate)
				{
					return Candidate.ActiveSlotId == Request.GetActingSlotId();
				});
		OutBattler = Snapshot.FindObservedBattler(Request.GetActingBattlerId());
		if (ActiveSlot == nullptr
			|| !ActiveSlot->bAvailable
			|| ActiveSlot->TrainerId != Request.GetDecisionOwnerTrainerId()
			|| ActiveSlot->BattlerId != Request.GetActingBattlerId()
			|| OutBattler == nullptr
			|| OutBattler->TrainerId != Request.GetDecisionOwnerTrainerId()
			|| !OutBattler->bPartySlotVisible)
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The selector request does not identify the observed active battler."));
			return false;
		}
		return true;
	}

	bool TryBuildOrdinarySlot(
		const FBattleObservedMove& Move,
		const int32 PresentationPosition,
		const FBattleDecisionRequest& Request,
		const FBattleSnapshot& Snapshot,
		const IBattleMoveDisplayResolver& Resolver,
		FBattleMoveSelectorSlotState& OutSlot,
		FBattleSelectionError& OutError)
	{
		OutSlot = FBattleMoveSelectorSlotState();
		FBattleOrdinaryMoveDisplayFacts Facts;
		if (!Resolver.TryResolveOrdinaryMove(Move.MoveId, Facts))
		{
			SetError(OutError, EBattleSelectionErrorCode::MissingMovePresentation,
				TEXT("The move resolver has no record for an assigned move."),
				Move.MoveId, Move.SlotIndex);
			return false;
		}
		if (Facts.MoveId != Move.MoveId
			|| !Facts.Text.IsValid()
			// Damaging moves may carry zero power: direct-damage moves author none.
			|| (Facts.Category == EBattleMoveCategory::Status ? Facts.Power != 0 : Facts.Power < 0)
			|| Facts.BasePP <= 0
			|| !Move.bPPVisible
			|| Move.MaxPP != Facts.BasePP
			|| Move.CurrentPP < 0
			|| Move.CurrentPP > Move.MaxPP)
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The assigned move's resolver and observed facts disagree."),
				Move.MoveId, Move.SlotIndex);
			return false;
		}

		FBattleMoveSelectorSlotState Candidate;
		Candidate.PresentationPosition = PresentationPosition;
		Candidate.Kind = EBattleMoveSelectorSlotKind::Ordinary;
		Candidate.EquippedSlotIndex = Move.SlotIndex;
		Candidate.NativeMoveId = Move.MoveId;
		Candidate.MoveDefinitionId = Move.MoveId.GetDefinitionId().GetName();
		Candidate.DisplayName = Facts.Text.DisplayName;
		Candidate.ShortDescription = Facts.Text.ShortDescription;
		Candidate.Power = Facts.Power;
		Candidate.PP.Kind = EBattleMoveDisplayPPKind::Numeric;
		Candidate.PP.CurrentPP = Move.CurrentPP;
		Candidate.PP.MaxPP = Move.MaxPP;
		if (!TryMapType(Facts.Type, Candidate.Type)
			|| !TryMapCategory(Facts.Category, Candidate.Category))
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The move has an invalid type or category."),
				Move.MoveId, Move.SlotIndex);
			return false;
		}
		if (Facts.bAlwaysHits)
		{
			if (Facts.Accuracy != 0)
			{
				SetError(OutError, EBattleSelectionErrorCode::InvalidMoveAccuracy,
					TEXT("An always-hit move has a numeric accuracy."),
					Move.MoveId, Move.SlotIndex);
				return false;
			}
			Candidate.Accuracy.Kind = EBattleMoveDisplayAccuracyKind::AlwaysHits;
		}
		else
		{
			if (Facts.Accuracy < 1 || Facts.Accuracy > 100)
			{
				SetError(OutError, EBattleSelectionErrorCode::InvalidMoveAccuracy,
					TEXT("A numeric move accuracy is outside 1 through 100."),
					Move.MoveId, Move.SlotIndex);
				return false;
			}
			Candidate.Accuracy.Kind = EBattleMoveDisplayAccuracyKind::NumericPercent;
			Candidate.Accuracy.NumericValue = Facts.Accuracy;
		}

		bool bDuplicateEffectiveness = false;
		const FBattleMoveEffectivenessKnowledge* Effectiveness =
			FindEffectiveness(Snapshot, Move.MoveId, bDuplicateEffectiveness);
		if (Effectiveness == nullptr
			|| bDuplicateEffectiveness
			|| !TryMapEffectiveness(Effectiveness->Value, Candidate.Effectiveness)
			|| ((Candidate.Category == EBattleMoveDisplayCategory::Status)
				!= (Candidate.Effectiveness == EBattleMoveDisplayEffectiveness::NotApplicable)))
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The assigned move has missing or contradictory effectiveness knowledge."),
				Move.MoveId, Move.SlotIndex);
			return false;
		}

		bool bDuplicateUnavailable = false;
		const FBattleUnavailableDecisionOption* Unavailable =
			FindUnavailableMove(Request, Move.MoveId, bDuplicateUnavailable);
		const bool bLegal = Request.GetLegalMoveIds().Contains(Move.MoveId);
		if (bDuplicateUnavailable || bLegal == (Unavailable != nullptr))
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The assigned move is not exactly one of legal or unavailable."),
				Move.MoveId, Move.SlotIndex);
			return false;
		}
		Candidate.bLegal = bLegal;
		if (bLegal)
		{
			if (Move.CurrentPP <= 0 && !IsRampageLockedRequest(Request))
			{
				SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("A legal assigned move has no visible PP."),
					Move.MoveId, Move.SlotIndex);
				return false;
			}
			if (!TryCreateBoundDecision(Request, Move.MoveId, Candidate.BoundDecision))
			{
				SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("A legal move did not produce its exact prevalidated decision."),
					Move.MoveId, Move.SlotIndex);
				return false;
			}
		}
		else if (!TryMapMoveUnavailableReason(
				Unavailable->Reason,
				Candidate.UnavailableReason,
				Candidate.UnavailableReasonText)
			|| (Unavailable->Reason == EBattleOptionUnavailableReason::NoPP
				&& Move.CurrentPP != 0)
			|| (Unavailable->Reason == EBattleOptionUnavailableReason::NoLegalTarget
				&& Move.CurrentPP <= 0))
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The assigned move's unavailable reason is unsupported or contradicts PP."),
				Move.MoveId, Move.SlotIndex);
			return false;
		}

		OutSlot = MoveTemp(Candidate);
		return true;
	}

	bool TryBuildStruggleSlot(
		const FBattleDecisionRequest& Request,
		const IBattleMoveDisplayResolver& Resolver,
		FBattleMoveSelectorSlotState& OutSlot,
		FBattleSelectionError& OutError)
	{
		OutSlot = FBattleMoveSelectorSlotState();
		const FBattleMoveDefinition& Definition =
			FBattleBuiltInMoveDefinitions::GetStruggle();
		FBattleMovePresentationText Text;
		if (!Resolver.TryResolveStruggle(Text))
		{
			SetError(OutError, EBattleSelectionErrorCode::MissingMovePresentation,
				TEXT("The separate Struggle presentation is missing."), Definition.Id);
			return false;
		}
		if (!Text.IsValid())
		{
			SetError(OutError, EBattleSelectionErrorCode::EmptyMovePresentationText,
				TEXT("The separate Struggle presentation text is empty."), Definition.Id);
			return false;
		}
		if (Definition.Category != EBattleMoveCategory::Physical
			|| Definition.Power != 50
			|| !Definition.bAlwaysHits
			|| Definition.Accuracy != 0
			|| !TryCreateBoundDecision(Request, Definition.Id, OutSlot.BoundDecision))
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The built-in Struggle definition or request is contradictory."),
				Definition.Id);
			return false;
		}

		OutSlot.PresentationPosition = 1;
		OutSlot.Kind = EBattleMoveSelectorSlotKind::Struggle;
		OutSlot.EquippedSlotIndex = INDEX_NONE;
		OutSlot.NativeMoveId = Definition.Id;
		OutSlot.MoveDefinitionId = Definition.Id.GetDefinitionId().GetName();
		OutSlot.DisplayName = Text.DisplayName;
		OutSlot.ShortDescription = Text.ShortDescription;
		OutSlot.Type = EBattleMoveDisplayType::None;
		OutSlot.Category = EBattleMoveDisplayCategory::Physical;
		OutSlot.Power = Definition.Power;
		OutSlot.Accuracy.Kind = EBattleMoveDisplayAccuracyKind::AlwaysHits;
		OutSlot.PP.Kind = EBattleMoveDisplayPPKind::Dash;
		OutSlot.Effectiveness = EBattleMoveDisplayEffectiveness::NotApplicable;
		OutSlot.bLegal = true;
		return true;
	}

	FBattleMoveSelectorSlotState MakeBlankSlot(const int32 PresentationPosition)
	{
		FBattleMoveSelectorSlotState Slot;
		Slot.PresentationPosition = PresentationPosition;
		return Slot;
	}
}

bool FBattlePresentationAdapter::TryBuildMoveSelectorProjection(
	const FBattleSnapshot& ObserverSnapshot,
	const FBattleDecisionRequest& PresentedRequest,
	const IBattleMoveDisplayResolver& MoveDisplayResolver,
	FBattleMoveSelectorProjection& OutProjection,
	FBattleSelectionError& OutError)
{
	OutProjection = FBattleMoveSelectorProjection();
	OutError.Reset();
	const FBattleObservedBattler* Battler = nullptr;
	if (!TryValidatePresentationContext(
		ObserverSnapshot,
		PresentedRequest,
		MoveDisplayResolver,
		Battler,
		OutError))
	{
		return false;
	}

	const FMoveId StruggleId = FBattleBuiltInMoveDefinitions::GetStruggleMoveId();
	const bool bStruggleRequest = PresentedRequest.GetLegalMoveIds().Num() == 1
		&& PresentedRequest.GetLegalMoveIds()[0] == StruggleId;
	FBattleMoveSelectorProjection Candidate;
	Candidate.Request = PresentedRequest;
	Candidate.Slots.Reserve(PresentationSelectorCapacity);

	if (bStruggleRequest)
	{
		FBattleMoveSelectorSlotState StruggleSlot;
		if (!TryBuildStruggleSlot(
			PresentedRequest, MoveDisplayResolver, StruggleSlot, OutError))
		{
			return false;
		}
		Candidate.Slots.Add(MoveTemp(StruggleSlot));
	}
	else
	{
		if (Battler->Moves.IsEmpty() || Battler->Moves.Num() > PresentationSelectorCapacity
			|| PresentedRequest.GetLegalMoveIds().Contains(StruggleId))
		{
			SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("The assigned move count or Struggle request shape is invalid."));
			return false;
		}

		TSet<FMoveId> SeenMoves;
		for (int32 Index = 0; Index < Battler->Moves.Num(); ++Index)
		{
			const FBattleObservedMove& Move = Battler->Moves[Index];
			if (!Move.MoveId.IsValid()
				|| Move.MoveId == StruggleId
				|| Move.SlotIndex != Index
				|| SeenMoves.Contains(Move.MoveId))
			{
				SetError(
					OutError,
					SeenMoves.Contains(Move.MoveId)
						? EBattleSelectionErrorCode::DuplicateAssignedMove
						: EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("The observed assigned-move order or identity is invalid."),
					Move.MoveId,
					Move.SlotIndex);
				return false;
			}
			SeenMoves.Add(Move.MoveId);

			FBattleMoveSelectorSlotState Slot;
			if (!TryBuildOrdinarySlot(
				Move,
				Index + 1,
				PresentedRequest,
				ObserverSnapshot,
				MoveDisplayResolver,
				Slot,
				OutError))
			{
				return false;
			}
			Candidate.Slots.Add(MoveTemp(Slot));
		}

		for (const FMoveId LegalMoveId : PresentedRequest.GetLegalMoveIds())
		{
			if (!SeenMoves.Contains(LegalMoveId))
			{
				SetError(OutError, EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("The request exposes a legal move that is not assigned."), LegalMoveId);
				return false;
			}
		}
	}

	while (Candidate.Slots.Num() < PresentationSelectorCapacity)
	{
		Candidate.Slots.Add(MakeBlankSlot(Candidate.Slots.Num() + 1));
	}
	OutProjection = MoveTemp(Candidate);
	return true;
}

#undef LOCTEXT_NAMESPACE

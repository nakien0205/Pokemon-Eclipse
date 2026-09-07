#include "Battle/BattleMoveDisplayResolver.h"

#include "BattleMoveDisplayResolverFactory.h"
#include "Battle/BattleActionQueue.h"

namespace
{
	class FBattleMoveDisplayResolver final : public IBattleMoveDisplayResolver
	{
	public:
		FBattleMoveDisplayResolver(
			const FBattleSnapshotReference& InCatalogReference,
			TMap<FMoveId, FBattleOrdinaryMoveDisplayFacts>&& InFacts,
			const FBattleMovePresentationText& InStruggleText)
			: CatalogReference(InCatalogReference)
			, Facts(MoveTemp(InFacts))
			, StruggleText(InStruggleText)
		{
		}

		virtual FBattleSnapshotReference GetCatalogReference() const override
		{
			return CatalogReference;
		}

		virtual bool TryResolveOrdinaryMove(
			const FMoveId MoveId,
			FBattleOrdinaryMoveDisplayFacts& OutFacts) const override
		{
			OutFacts = FBattleOrdinaryMoveDisplayFacts();
			const FBattleOrdinaryMoveDisplayFacts* Found = Facts.Find(MoveId);
			if (Found == nullptr)
			{
				return false;
			}
			OutFacts = *Found;
			return true;
		}

		virtual bool TryResolveStruggle(FBattleMovePresentationText& OutText) const override
		{
			OutText = FBattleMovePresentationText();
			if (!StruggleText.IsValid())
			{
				return false;
			}
			OutText = StruggleText;
			return true;
		}

	private:
		FBattleSnapshotReference CatalogReference;
		TMap<FMoveId, FBattleOrdinaryMoveDisplayFacts> Facts;
		FBattleMovePresentationText StruggleText;
	};

	void SetError(
		FBattleSelectionError& OutError,
		const EBattleSelectionErrorCode Code,
		const FMoveId MoveId,
		const TCHAR* Diagnostic)
	{
		OutError.Reset();
		OutError.Code = Code;
		OutError.MoveId = MoveId;
		OutError.Diagnostic = Diagnostic;
	}

	bool IsSupportedStep1Move(const FBattleMoveDefinition& Move)
	{
		if (Move.Effects.Num() != 1
			|| Move.Category == EBattleMoveCategory::Status
			|| Move.Power <= 0
			|| !Move.bUsesPP
			|| Move.BasePP <= 0)
		{
			return false;
		}

		const FBattleMoveEffectDescriptor& Effect = Move.Effects[0];
		const bool bSupportedTarget =
			(Move.TargetClass == EBattleTargetClass::SelectedOpponent
				&& Effect.Target == EBattleEffectTarget::ResolvedTarget)
			|| ((Move.TargetClass == EBattleTargetClass::FixedOpponentSpreadSet
					|| Move.TargetClass == EBattleTargetClass::FixedSpreadSet)
				&& Effect.Target == EBattleEffectTarget::AllResolvedTargets);
		return Effect.Order == 0
			&& Effect.Kind == EBattleMoveEffectKind::Damage
			&& bSupportedTarget
			&& !Effect.ConditionId.IsValid()
			&& !Effect.ItemId.IsValid()
			&& Effect.HeldItemOperation == EBattleMoveHeldItemOperation::None
			&& Effect.Stat == static_cast<EBattleStat>(255)
			&& Effect.ChanceNumerator == 1
			&& Effect.ChanceDenominator == 1
			&& Effect.MagnitudeNumerator == 0
			&& Effect.MagnitudeDenominator == 1
			&& Effect.MinimumCount == 0
			&& Effect.MaximumCount == 0
			&& Effect.DurationTurns == 0
			&& Effect.LayerCount == 0
			&& Effect.Flags == EBattleMoveEffectFlags::None;
	}
}

bool TryCreateBattleMoveDisplayResolver(
	const FBattleDefinitionCatalog& Catalog,
	const FBattleSnapshotReference& CatalogReference,
	const TConstArrayView<FMoveId> RequiredMoveIds,
	const TConstArrayView<FBattleMovePresentationSourceRecord> PresentationRecords,
	const FBattleMovePresentationText& StruggleText,
	TSharedPtr<const IBattleMoveDisplayResolver>& OutResolver,
	FBattleSelectionError& OutError)
{
	OutResolver.Reset();
	OutError.Reset();
	if (!Catalog.IsValid() || !CatalogReference.IsValid())
	{
		SetError(
			OutError,
			EBattleSelectionErrorCode::ContradictoryMoveData,
			FMoveId(),
			TEXT("The catalog or its snapshot reference is invalid."));
		return false;
	}

	TArray<FMoveId> UniqueRequiredMoves;
	for (const FMoveId MoveId : RequiredMoveIds)
	{
		if (!MoveId.IsValid() || MoveId == FBattleBuiltInMoveDefinitions::GetStruggleMoveId())
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::ShowcaseAssignmentsMismatch,
				MoveId,
				TEXT("The ordinary resolver input contains an invalid or system move identity."));
			return false;
		}
		if (UniqueRequiredMoves.Contains(MoveId))
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::DuplicateAssignedMove,
				MoveId,
				TEXT("The same ordinary move is assigned more than once."));
			return false;
		}
		UniqueRequiredMoves.Add(MoveId);
	}

	TMap<FMoveId, FBattleMovePresentationText> TextByMove;
	for (const FBattleMovePresentationSourceRecord& Record : PresentationRecords)
	{
		if (!Record.MoveId.IsValid() || TextByMove.Contains(Record.MoveId))
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::ShowcaseAssignmentsMismatch,
				Record.MoveId,
				TEXT("The ordinary presentation source contains an invalid or duplicate identity."));
			return false;
		}
		TextByMove.Add(Record.MoveId, Record.Text);
	}

	TMap<FMoveId, FBattleOrdinaryMoveDisplayFacts> Facts;
	for (const FMoveId MoveId : UniqueRequiredMoves)
	{
		const FBattleMoveDefinition* Move = Catalog.FindMove(MoveId);
		if (Move == nullptr)
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::MissingMoveDefinition,
				MoveId,
				TEXT("An assigned ordinary move has no catalog definition."));
			return false;
		}

		const FBattleMovePresentationText* Text = TextByMove.Find(MoveId);
		if (Text == nullptr)
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::MissingMovePresentation,
				MoveId,
				TEXT("An assigned ordinary move has no presentation row."));
			return false;
		}
		if (!Text->IsValid())
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::EmptyMovePresentationText,
				MoveId,
				TEXT("An assigned ordinary move has empty localized text."));
			return false;
		}
		if (!IsSupportedStep1Move(*Move))
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::UnsupportedMoveEffect,
				MoveId,
				TEXT("An assigned ordinary move is not a single direct-damage move."));
			return false;
		}
		if ((Move->bAlwaysHits && Move->Accuracy != 0)
			|| (!Move->bAlwaysHits && (Move->Accuracy < 1 || Move->Accuracy > 100)))
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::InvalidMoveAccuracy,
				MoveId,
				TEXT("An assigned ordinary move has contradictory accuracy facts."));
			return false;
		}

		FBattleOrdinaryMoveDisplayFacts DisplayFacts;
		DisplayFacts.MoveId = Move->Id;
		DisplayFacts.Type = Move->Type;
		DisplayFacts.Category = Move->Category;
		DisplayFacts.Power = Move->Power;
		DisplayFacts.BasePP = Move->BasePP;
		DisplayFacts.bAlwaysHits = Move->bAlwaysHits;
		DisplayFacts.Accuracy = Move->Accuracy;
		DisplayFacts.Text = *Text;
		Facts.Add(MoveId, MoveTemp(DisplayFacts));
	}
	if (TextByMove.Num() != UniqueRequiredMoves.Num())
	{
		SetError(
			OutError,
			EBattleSelectionErrorCode::ShowcaseAssignmentsMismatch,
			FMoveId(),
			TEXT("The ordinary presentation source contains an unassigned row."));
		return false;
	}

	if (!StruggleText.IsValid())
	{
		SetError(
			OutError,
			EBattleSelectionErrorCode::EmptyMovePresentationText,
			FBattleBuiltInMoveDefinitions::GetStruggleMoveId(),
			TEXT("The separate Struggle presentation text is empty."));
		return false;
	}

	OutResolver = MakeShared<FBattleMoveDisplayResolver>(
		CatalogReference,
		MoveTemp(Facts),
		StruggleText);
	return OutResolver.IsValid();
}

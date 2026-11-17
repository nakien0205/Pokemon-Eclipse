#include "Battle/BattleMoveDisplayResolver.h"

#include "BattleMoveDisplayResolverFactory.h"
#include "Battle/BattleActionQueue.h"

namespace BattleMoveDisplayResolverPrivate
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

	bool HasOrdinaryDisplayShape(const FBattleMoveDefinition& Move)
	{
		// The validated catalog and BattleEngine own effects. The resolver copies
		// only the bounded display facts needed by an ordinary equipped move.
		return Move.bUsesPP && Move.BasePP > 0
			&& ((Move.Category == EBattleMoveCategory::Status && Move.Power == 0)
				|| ((Move.Category == EBattleMoveCategory::Physical
					|| Move.Category == EBattleMoveCategory::Special) && Move.Power >= 0));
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
	using namespace BattleMoveDisplayResolverPrivate;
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
		if (!HasOrdinaryDisplayShape(*Move))
		{
			SetError(
				OutError,
				EBattleSelectionErrorCode::UnsupportedMoveEffect,
				MoveId,
				TEXT("An assigned ordinary move has unsupported category, power, or PP facts."));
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

#include "UI/BattleSelectionErrorText.h"

#define LOCTEXT_NAMESPACE "BattleSelectionErrorText"

namespace
{
	FText MoveIdText(const FBattleSelectionError& Error)
	{
		return Error.MoveId.IsValid()
			? FText::FromName(Error.MoveId.GetDefinitionId().GetName())
			: FText::GetEmpty();
	}

	FText RejectionReasonText(const EBattleRejectionReason Reason)
	{
		switch (Reason)
		{
		case EBattleRejectionReason::InvalidSetup: return FText::FromString(TEXT("InvalidSetup"));
		case EBattleRejectionReason::InvalidDecision: return FText::FromString(TEXT("InvalidDecision"));
		case EBattleRejectionReason::StaleStateVersion: return FText::FromString(TEXT("StaleStateVersion"));
		case EBattleRejectionReason::NoPendingDecision: return FText::FromString(TEXT("NoPendingDecision"));
		case EBattleRejectionReason::WrongDecisionOwner: return FText::FromString(TEXT("WrongDecisionOwner"));
		case EBattleRejectionReason::WrongActingBattler: return FText::FromString(TEXT("WrongActingBattler"));
		case EBattleRejectionReason::WrongRequestKind: return FText::FromString(TEXT("WrongRequestKind"));
		case EBattleRejectionReason::IllegalAction: return FText::FromString(TEXT("IllegalAction"));
		case EBattleRejectionReason::IllegalMove: return FText::FromString(TEXT("IllegalMove"));
		case EBattleRejectionReason::IllegalSwitch: return FText::FromString(TEXT("IllegalSwitch"));
		case EBattleRejectionReason::IllegalItem: return FText::FromString(TEXT("IllegalItem"));
		case EBattleRejectionReason::IllegalTarget: return FText::FromString(TEXT("IllegalTarget"));
		case EBattleRejectionReason::TerminalState: return FText::FromString(TEXT("TerminalState"));
		case EBattleRejectionReason::InvalidCheckpoint: return FText::FromString(TEXT("InvalidCheckpoint"));
		case EBattleRejectionReason::RefreshNotAllowed: return FText::FromString(TEXT("RefreshNotAllowed"));
		case EBattleRejectionReason::SerializationFailure: return FText::FromString(TEXT("SerializationFailure"));
		case EBattleRejectionReason::DecisionSequenceNotStarted: return FText::FromString(TEXT("DecisionSequenceNotStarted"));
		case EBattleRejectionReason::InvalidDecisionBatch: return FText::FromString(TEXT("InvalidDecisionBatch"));
		case EBattleRejectionReason::WrongDecisionCount: return FText::FromString(TEXT("WrongDecisionCount"));
		case EBattleRejectionReason::WrongDecisionOrder: return FText::FromString(TEXT("WrongDecisionOrder"));
		case EBattleRejectionReason::CheckpointPreparationFailed: return FText::FromString(TEXT("CheckpointPreparationFailed"));
		case EBattleRejectionReason::CheckpointRandomStageFailed: return FText::FromString(TEXT("CheckpointRandomStageFailed"));
		case EBattleRejectionReason::StaleCheckpointIdentity: return FText::FromString(TEXT("StaleCheckpointIdentity"));
		case EBattleRejectionReason::RandomTransactionCommitFailed: return FText::FromString(TEXT("RandomTransactionCommitFailed"));
		default: return FText::FromString(TEXT("None"));
		}
	}
}

bool TryBuildBattleSelectionErrorText(
	const FBattleSelectionError& Error,
	FText& OutText)
{
	OutText = FText::GetEmpty();
	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("MoveId"), MoveIdText(Error));
	Arguments.Add(TEXT("N"), Error.CandidateCount);
	Arguments.Add(TEXT("Reason"), RejectionReasonText(Error.RejectionReason));

	switch (Error.Code)
	{
	case EBattleSelectionErrorCode::DuplicateAssignedMove:
		OutText = FText::Format(
			LOCTEXT("DuplicateAssignedMove", "This Pokémon has the same move in more than one slot: {MoveId}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::ShowcaseAssignmentsMismatch:
		OutText = LOCTEXT(
			"ShowcaseAssignmentsMismatch",
			"The showcase move assignments do not match the approved configuration.");
		return true;
	case EBattleSelectionErrorCode::MissingMoveDefinition:
		OutText = FText::Format(
			LOCTEXT("MissingMoveDefinition", "A required move definition is missing: {MoveId}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::MissingMovePresentation:
		OutText = FText::Format(
			LOCTEXT("MissingMovePresentation", "Move presentation data is missing: {MoveId}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::EmptyMovePresentationText:
		OutText = FText::Format(
			LOCTEXT("EmptyMovePresentationText", "A move name or description is empty: {MoveId}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::UnsupportedMoveEffect:
		OutText = FText::Format(
			LOCTEXT("UnsupportedMoveEffect", "This move uses an unsupported effect: {MoveId}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::InvalidMoveAccuracy:
		OutText = FText::Format(
			LOCTEXT("InvalidMoveAccuracy", "This move has invalid accuracy data: {MoveId}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::ContradictoryMoveData:
		OutText = FText::Format(
			LOCTEXT("ContradictoryMoveData", "Move information does not match the current battle data: {MoveId}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::InvalidHoldThreshold:
		OutText = LOCTEXT(
			"InvalidHoldThreshold",
			"Move Details hold time must be greater than zero.");
		return true;
	case EBattleSelectionErrorCode::InvalidOpponentCandidateCount:
		OutText = FText::Format(
			LOCTEXT("InvalidOpponentCandidateCount", "Opponent legal-choice count must be between 1 and 4; received {N}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::OpponentPolicyWrongOwner:
		OutText = LOCTEXT(
			"OpponentPolicyWrongOwner",
			"The opponent decision belongs to the wrong Trainer.");
		return true;
	case EBattleSelectionErrorCode::OpponentPolicyIllegalTarget:
		OutText = LOCTEXT(
			"OpponentPolicyIllegalTarget",
			"The opponent selected an illegal target.");
		return true;
	case EBattleSelectionErrorCode::OpponentPolicyStale:
		OutText = LOCTEXT(
			"OpponentPolicyStale",
			"The opponent decision request changed before selection completed.");
		return true;
	case EBattleSelectionErrorCode::OpponentPolicyRandomFailure:
		OutText = LOCTEXT(
			"OpponentPolicyRandomFailure",
			"Opponent move-selection RNG failed.");
		return true;
	case EBattleSelectionErrorCode::OpponentPolicyRejected:
		OutText = FText::Format(
			LOCTEXT("OpponentPolicyRejected", "The opponent decision was rejected: {Reason}."),
			Arguments);
		return true;
	case EBattleSelectionErrorCode::OpponentPolicyInternalFailure:
		OutText = LOCTEXT(
			"OpponentPolicyInternalFailure",
			"Opponent move selection failed internally.");
		return true;
	default:
		return false;
	}
}

#undef LOCTEXT_NAMESPACE

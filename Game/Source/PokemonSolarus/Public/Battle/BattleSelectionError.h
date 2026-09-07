#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDecision.h"

#include "BattleSelectionError.generated.h"

/** Stable Step 1 failure identity. Presentation owns the localized wording. */
UENUM(BlueprintType)
enum class EBattleSelectionErrorCode : uint8
{
	None = 0,
	DuplicateAssignedMove,
	ShowcaseAssignmentsMismatch,
	MissingMoveDefinition,
	MissingMovePresentation,
	EmptyMovePresentationText,
	UnsupportedMoveEffect,
	InvalidMoveAccuracy,
	ContradictoryMoveData,
	InvalidHoldThreshold,
	InvalidOpponentCandidateCount,
	OpponentPolicyWrongOwner,
	OpponentPolicyIllegalTarget,
	OpponentPolicyStale,
	OpponentPolicyRandomFailure,
	OpponentPolicyRejected,
	OpponentPolicyInternalFailure
};

/** Typed diagnostic payload shared by Battle and functional presentation code. */
struct POKEMONSOLARUS_API FBattleSelectionError
{
	EBattleSelectionErrorCode Code = EBattleSelectionErrorCode::None;
	FMoveId MoveId;
	FSourcePokemonId SourcePokemonId;
	FTrainerId TrainerId;
	FBattlerId BattlerId;
	FActiveSlotId ActiveSlotId;
	int32 SlotIndex = INDEX_NONE;
	int32 CandidateCount = 0;
	EBattleRejectionReason RejectionReason = EBattleRejectionReason::None;
	uint64 RequestStateVersion = 0;
	FString Diagnostic;

	[[nodiscard]] bool IsSet() const
	{
		return Code != EBattleSelectionErrorCode::None;
	}

	void Reset()
	{
		*this = FBattleSelectionError();
	}
};

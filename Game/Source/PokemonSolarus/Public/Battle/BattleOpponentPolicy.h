#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleSelectionError.h"

/** Result family for the bounded Step 1 opponent operation. */
enum class EBattleOpponentPolicyStatus : uint8
{
	Accepted = 0,
	NoDecisionRequired,
	Failed
};

/** Immutable-by-interface result of one bounded opponent-policy call. */
class POKEMONSOLARUS_API FBattleOpponentPolicyResult
{
public:
	[[nodiscard]] static FBattleOpponentPolicyResult MakeAccepted(
		const FBattleResolution& Resolution)
	{
		FBattleOpponentPolicyResult Result;
		if (!Resolution.IsValid() || !Resolution.WasAccepted())
		{
			return MakeFailed(EBattleSelectionErrorCode::OpponentPolicyInternalFailure);
		}
		Result.Status = EBattleOpponentPolicyStatus::Accepted;
		Result.AcceptedResolution = Resolution;
		return Result;
	}

	[[nodiscard]] static FBattleOpponentPolicyResult MakeNoDecisionRequired()
	{
		FBattleOpponentPolicyResult Result;
		Result.Status = EBattleOpponentPolicyStatus::NoDecisionRequired;
		return Result;
	}

	[[nodiscard]] static FBattleOpponentPolicyResult MakeFailed(
		const FBattleSelectionError& Error)
	{
		FBattleOpponentPolicyResult Result;
		Result.Status = EBattleOpponentPolicyStatus::Failed;
		Result.Error = Error.IsSet()
			? Error
			: FBattleSelectionError{EBattleSelectionErrorCode::OpponentPolicyInternalFailure};
		return Result;
	}

	[[nodiscard]] static FBattleOpponentPolicyResult MakeFailed(
		const EBattleSelectionErrorCode Code)
	{
		FBattleSelectionError Error;
		Error.Code = Code;
		return MakeFailed(Error);
	}

	[[nodiscard]] EBattleOpponentPolicyStatus GetStatus() const { return Status; }
	[[nodiscard]] bool WasAccepted() const
	{
		return Status == EBattleOpponentPolicyStatus::Accepted;
	}
	[[nodiscard]] bool IsNoDecisionRequired() const
	{
		return Status == EBattleOpponentPolicyStatus::NoDecisionRequired;
	}
	[[nodiscard]] const TOptional<FBattleResolution>& GetAcceptedResolution() const
	{
		return AcceptedResolution;
	}
	[[nodiscard]] const TOptional<FBattleSelectionError>& GetError() const
	{
		return Error;
	}

private:
	EBattleOpponentPolicyStatus Status = EBattleOpponentPolicyStatus::Failed;
	TOptional<FBattleResolution> AcceptedResolution;
	TOptional<FBattleSelectionError> Error;
};

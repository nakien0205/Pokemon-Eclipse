#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDecision.h"
#include "Battle/BattleRandom.h"
#include "Battle/BattleSelectionError.h"

class FBattleDefinitionCatalog;
class FBattleSnapshot;

namespace BattleOpponentStrategicSelectorPrivate
{
	/** Non-negative exact rational used by the bounded strategic score. */
	struct FCheckedRational
	{
		[[nodiscard]] static bool TryCreate(
			int64 InNumerator,
			int64 InDenominator,
			FCheckedRational& OutValue);

		[[nodiscard]] static bool TryMultiply(
			const FCheckedRational& Left,
			const FCheckedRational& Right,
			FCheckedRational& OutValue);

		/** Returns -1, 0, or 1 without approximate comparison. */
		[[nodiscard]] static bool TryCompare(
			const FCheckedRational& Left,
			const FCheckedRational& Right,
			int32& OutComparison);

		[[nodiscard]] int64 GetNumerator() const { return Numerator; }
		[[nodiscard]] int64 GetDenominator() const { return Denominator; }

	private:
		int64 Numerator = 0;
		int64 Denominator = 1;
	};

	/**
	 * Scores the existing ordered legal candidates and resolves only an exact
	 * top tie through the supplied resolution-scoped staged RNG.
	 */
	[[nodiscard]] bool TrySelectStrategicCandidate(
		const FBattleDecisionRequest& Request,
		TConstArrayView<FBattleDecision> Candidates,
		const FBattleSnapshot& Observation,
		const FBattleDefinitionCatalog& Catalog,
		const FBattleRandomContext& BaseRandomContext,
		IBattleRandom& Random,
		int32& OutSelectedIndex,
		FBattleSelectionError& OutError);
}

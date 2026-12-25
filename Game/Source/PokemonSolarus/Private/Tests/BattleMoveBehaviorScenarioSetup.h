#pragma once

#if WITH_DEV_AUTOMATION_TESTS

// Private to the MoveBehavior scenario harness: starting conditions that the single-battle and the
// Double battle runners both prepare.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "BattleTestRandom.h"

namespace BattleMoveBehaviorScenarioSupportPrivate
{
	/** Adds the draws a scenario names by rule purpose. */
	void AddOtherDraws(
		const TArray<TPair<const TCHAR*, uint32>>& OtherDraws,
		TArray<BattleTest::FBattleExpectedRandomDraw>& Draws);

	/** A seeded status needs its trigger registrations, as if it had been applied in battle. */
	bool TrySeedStatus(FBattleEngineState& State, uint64 BattlerValue, const FConditionId& Status);
}

#endif

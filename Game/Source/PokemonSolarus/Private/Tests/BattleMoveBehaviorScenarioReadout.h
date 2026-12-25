#pragma once

#if WITH_DEV_AUTOMATION_TESTS

// Private to the MoveBehavior scenario harness: reads the finished battle for the single-battle and the
// Double battle runners.

#include "BattleMoveBehaviorScenarioTestSupport.h"

namespace BattleMoveBehaviorScenarioSupportPrivate
{
	/** The battler's usable held item, or None. */
	FName GetUsableItem(const FBattleBattlerState& Battler);

	/** Ability activations and reveals published over the whole battle. */
	BattleMoveBehaviorScenarioPrivate::FAbilityObservations ReadAbilityObservations(const FBattleEngineState& State);

	/** Every battler's final state and the published transformations. */
	BattleMoveBehaviorScenarioPrivate::FFormObservations ReadFormObservations(const FBattleEngineState& State);

	/** One event as a line of the log a failed check prints. */
	FString DescribeEvent(const FBattleEvent& Event);
}

#endif

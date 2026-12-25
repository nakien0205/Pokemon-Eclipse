#pragma once

#if WITH_DEV_AUTOMATION_TESTS

// Shared by the MoveBehavior tests of moves whose power depends on the battle (Gen VII). Each
// row states the power the move must have, and the exact damage is computed from it.

#include "BattleMoveBehaviorScenarioTestSupport.h"

namespace BattleMoveBehaviorPowerPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	/** Snorlax: 235 HP, Normal type, so Flail alone gets the same-type bonus. */
	inline const FSide User = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	constexpr int32 UserMaxHP = 235;
	/** Blastoise, the scenario's default target: 154 HP. */
	constexpr int32 TargetMaxHP = 154;

	struct FPowerCase
	{
		const TCHAR* Label;
		const TCHAR* Move;
		int32 Power;
		TFunction<void(FScenario&)> Arrange = [](FScenario&) {};
	};

	/**
	 * Damage of a maximum roll without a critical hit, written out from the damage formula. It
	 * knows the types that Water resists or is weak to, and is neutral against any other target.
	 */
	int32 ExpectedDamage(
		const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario,
		int32 Power);

	/**
	 * Runs every case and compares the damage of the move's last use. By default the target uses
	 * Swords Dance, which never changes its own HP, Speed, or defenses.
	 */
	bool CheckPowers(FAutomationTestBase& Test, const TArray<FPowerCase>& Cases);
}

#endif

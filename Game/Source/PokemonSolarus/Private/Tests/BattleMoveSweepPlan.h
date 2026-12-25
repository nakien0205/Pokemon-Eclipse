#pragma once

#if WITH_DEV_AUTOMATION_TESTS

// Reads the move interaction sweep plan that Game/Tools/MoveSweep/move_sweep_plan.py writes.
// Each case names an attacker, a defender, and the engine setup (setup move, stages, items,
// forced dice) for one interaction class of one move. The runner is
// BattleMoveSweepTests.cpp; this file only owns the plan contract.

#include "CoreMinimal.h"
#include "Battle/BattleStatStages.h"

namespace BattleMoveSweepPlan
{
	/** One battler of a sweep case. */
	struct FSweepSide
	{
		FString Species;
		FString Ability;
		FString Item;
		TArray<TPair<EBattleStat, int32>> Stages;
	};

	/** One engine run of the sweep. */
	struct FSweepCase
	{
		FString Id;
		FString Move;
		FString Check;
		FSweepSide Attacker;
		FSweepSide Defender;
		bool bDouble = false;
		FString OpponentMove;
		/** The target moves first (a faster setup move on turn 1). */
		bool bOpponentFirst = false;
		FString AttackerStatus;
		FString DefenderStatus;
		int32 AttackerHPDivisor = 0;
		bool bCritical = false;
		bool bMaxRoll = true;
		bool bSecondaryHits = false;
		bool bAccuracyMisses = false;
		/** The target has a benched replacement, so a knockout does not end the battle. */
		bool bOpponentReserve = false;
	};

	/** Default plan location: <ProjectDir>/Tools/MoveSweep/out/plan.json. */
	FString GetDefaultPlanPath();

	/** Parses every case of every planned move; false with an error when the file is malformed. */
	bool TryLoadPlan(const FString& Path, TArray<FSweepCase>& OutCases, FString& OutError);
}

#endif

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

// Shared harness for the MoveBehavior scenario tests: scripted production-catalog battles
// that check the observable behavior a move batch promises. A single-battle scenario is
// one table row (matchup, forced dice rolls by rule purpose, expected result); a spread
// scenario plays one Double battle turn and reports what the move did to every other
// active battler. Each test file owns one behavior family and uses these helpers.

#include "CoreMinimal.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleStatStages.h"
#include "Templates/Function.h"

class FAutomationTestBase;

namespace BattleMoveBehaviorScenarioPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	inline constexpr uint64 PlayerTrainer = 1;
	inline constexpr uint64 OpponentTrainer = 2;
	inline constexpr uint64 PlayerBattler = 11;
	inline constexpr uint64 OpponentBattler = 21;
	inline constexpr uint64 OpponentReserveBattler = 22;
	inline constexpr uint64 PlayerReserveBattler = 13;
	inline constexpr uint32 Maximum = TNumericLimits<uint32>::Max();

	/** One side of a scripted single battle. */
	struct FSide
	{
		const TCHAR* Species = TEXT("Species.Charizard");
		const TCHAR* Ability = TEXT("Ability.Blaze");
		int32 Level = 50;
		int32 Speed = 100;
		int32 CurrentHP = INDEX_NONE;
		/** Held item the battler starts with, or none. */
		const TCHAR* HeldItem = nullptr;
	};

	/** Forced dice: accuracy, critical, damage roll, secondary chance, multi-hit count. */
	struct FDice
	{
		uint32 Accuracy = 0;          // 0 always hits; 99 misses anything below 100.
		uint32 Critical = Maximum;    // Maximum never crits.
		uint32 DamageRoll = Maximum;  // Maximum is the 100% roll.
		uint32 Secondary = 0;         // 0 always triggers; 99 never does below 100%.
		uint32 MultiHit = 0;          // 0 -> 2 hits, 7 -> 3, 14 -> 4, 19 -> 5.
		uint32 FreezeThaw = Maximum;  // Only 0 thaws a frozen battler naturally.
		/** When set, the secondary-chance draws in the order the engine asks; the last repeats. */
		TArray<uint32> SecondaryDraws;
		/** When set, the accuracy draws in the order the engine asks (replaces Accuracy); the last repeats. */
		TArray<uint32> AccuracyDraws;
		/** Rampage length: 0 -> 2 turns in all, Maximum -> 3. */
		uint32 Rampage = 0;
		/** Draws for other rule purposes by name (for example contact abilities); unnamed ones draw their minimum. */
		TArray<TPair<const TCHAR*, uint32>> OtherDraws;
	};

	/** Observable outcome of the player's move in its turn. */
	struct FOutcome
	{
		int32 TargetHPLost = 0;
		int32 TargetHPAfter = 0;
		int32 DamageEvents = 0;
		bool bImmune = false;
		bool bMissed = false;
		/** The player's move could not reach the target (semi-invulnerable). */
		bool bUnreachable = false;
		bool bTargetFlinched = false;
		bool bTargetUsedMove = false;
		bool bPlayerMovedFirst = false;
		int32 PlayerHPBefore = 0;
		int32 PlayerHPAfter = 0;
		FConditionId TargetMajorStatus;
		bool bTargetConfused = false;
		FBattleStatStages PlayerStages;
		FBattleStatStages TargetStages;
		/** Highest critical stage the player's move checked against the target; -1 when unchecked. */
		int32 CriticalStage = -1;
		bool bCritical = false;
		/** Inclusive maximum of the critical draw (23 = 1/24, 7 = 1/8); -1 when nothing was drawn. */
		int64 CriticalDrawMaximum = -1;
		/** Damage events from the player's move against the target, one entry per turn. */
		TArray<int32> DamageEventsByTurn;
		/** Player HP at the end of each turn's actions. */
		TArray<int32> PlayerHPAfterTurn;
		bool bTargetUsedMoveLastTurn = false;
		/** Target HP after the last turn's actions, before any end-of-turn effects. */
		int32 TargetHPBeforeEndTurn = 0;
		int32 TargetMaxHP = 0;
		int32 PlayerMaxHP = 0;
		/** HP the player's move removed from the target or its Substitute (each Damage event's size). */
		int32 TargetDamageDealt = 0;
		/** Volatile conditions the target holds after the run. */
		TArray<FConditionId> TargetVolatiles;
		/** Whether each battler still holds a usable item after the run. */
		bool bTargetHoldsItem = false;
		bool bPlayerHoldsItem = false;
		bool bTargetPartiallyTrapped = false;
		FConditionId PlayerMajorStatus;
		/** Secondary-chance draws the run made. */
		int32 SecondaryDraws = 0;
		/** Switched events in the run (a forced switch publishes one). */
		int32 SwitchEvents = 0;
		/** Read only with FScenario::bReadTargetSwitchLegality: the target may choose Switch next turn. */
		bool bTargetCanSwitchNextTurn = false;
		/** Volatile conditions the player holds after the run. */
		TArray<FConditionId> PlayerVolatiles;
		/** EffectFailed events published by the player's move. */
		int32 PlayerMoveFailures = 0;
		/** PP of the player's Move spent over the run. */
		int32 PlayerMovePPSpent = 0;
		bool bPlayerConfused = false;
		/** Read only with FScenario::bReadPlayerNextTurn: the player's next-turn request. */
		TArray<FMoveId> PlayerNextLegalMoves;
		TArray<EBattleActionKind> PlayerNextLegalKinds;
		/** Unavailable options of any kind in the player's next request with reason RampageLocked. */
		int32 PlayerNextRampageLockedOptions = 0;
		/** Battle outcome and cause after the run (InProgress while the battle continues). */
		EBattleOutcome BattleOutcome = EBattleOutcome::InProgress;
		EBattleOutcomeCause OutcomeCause = EBattleOutcomeCause::None;
		FString EventLog;
	};

	/** Reads one stat stage, or a sentinel that fails any expectation. */
	int32 Stage(const FBattleStatStages& Stages, EBattleStat Stat);

	/** One stat stage a battler starts the scenario with. */
	struct FStartStage
	{
		EBattleStat Stat = EBattleStat::Attack;
		int32 Stage = 0;
	};

	struct FScenario
	{
		const TCHAR* Label;
		const TCHAR* Move;
		const TCHAR* OpponentMove = TEXT("Move.Harden");
		/** When set, the player uses this move on turn 1 and Move on later turns (needs Turns >= 2). */
		const TCHAR* PlayerFirstTurnMove = nullptr;
		FSide Player;
		FSide Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
		FDice Dice;
		/** Turns played with the same moves; a two-turn move releases on turn 2. */
		int32 Turns = 1;
		/** Resolve the last turn's end-of-turn effects too (earlier turns always resolve). */
		bool bResolveLastEndTurn = false;
		/** Major status the player starts with, or none. */
		FConditionId PlayerStatus;
		/** Give the opponent a benched Snorlax, so a forced switch has a replacement. */
		bool bOpponentReserve = false;
		/** Stat stages the opponent starts with. */
		TArray<FStartStage> OpponentStartStages;
		/** Stat stages the player starts with. */
		TArray<FStartStage> PlayerStartStages;
		/** When above 0, the player starts at MaxHP / PlayerHPDivisor. */
		int32 PlayerHPDivisor = 0;
		/**
		 * After the outcome is read, resolve the end of turn and lock the next turn's
		 * choices to read whether the target may switch (trapping moves).
		 */
		bool bReadTargetSwitchLegality = false;
		/** A move the player knows but never chooses (it shows up in the player's requests). */
		const TCHAR* PlayerSpareMove = nullptr;
		/** Give the player a benched Snorlax, so Switch is otherwise legal. */
		bool bPlayerReserve = false;
		/** After the outcome is read, resolve the end of turn and lock the next turn's choices to read the player's request. */
		bool bReadPlayerNextTurn = false;
	};

	/** Builds the battle, plays the scenario's turns, and reports what the player's move did. */
	bool TryRun(
		const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario,
		FOutcome& OutOutcome,
		FString& OutError);

	/** Runs one scenario and reports a failure with the event log when a check fails. */
	bool Check(
		FAutomationTestBase& Test,
		const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario,
		TFunctionRef<bool(FAutomationTestBase&, const FOutcome&)> Expect);

	/** Loads the production catalog, reporting a test error when it fails. */
	bool LoadCatalog(FAutomationTestBase& Test, FCatalogFixture& Fixture);

	inline const FSide Ghost = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 50};
	inline const FSide NormalType = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	inline const FSide InnerFocus = {TEXT("Species.Dragonite"), TEXT("Ability.InnerFocus"), 50, 50};
	inline const FSide GrassType = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 50};
	inline const FSide Bulky = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
}

namespace BattleMoveBehaviorSpreadScenarioPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	inline constexpr uint64 AllyBattler = 12;
	inline constexpr uint64 OpponentRightBattler = 22;
	inline constexpr uint64 OtherBattlers[] = {AllyBattler, OpponentBattler, OpponentRightBattler};

	/** What the player's spread move did to one other active battler. */
	struct FTargetOutcome
	{
		int32 HPLost = 0;
		int32 MaxHP = 0;
		int32 DamageEvents = 0;
		bool bFlinched = false;
		FConditionId MajorStatus;
		FBattleStatStages Stages;
	};

	/**
	 * A Double battle: the player's left battler (fastest) uses Move, the other three use
	 * Harden. Every other battler is a Blastoise, which none of the batch's effects skip.
	 */
	struct FSpreadScenario
	{
		const TCHAR* Label;
		const TCHAR* Move;
		/** Secondary-chance draws in the order the engine asks for them; the last repeats. */
		TArray<uint32> SecondaryDraws = {0};
		/** Turns played with the same moves; a two-turn move releases on turn 2. */
		int32 Turns = 1;
		/** The spread user and every other battler (ally and both opponents). */
		FSide User = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 200};
		FSide Others = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
		/** Damage roll draw: 0 is the 100% roll, 15 the 85% roll. */
		uint32 DamageRoll = Maximum;
	};

	struct FSpreadOutcome
	{
		FTargetOutcome Ally;
		FTargetOutcome OpponentLeft;
		FTargetOutcome OpponentRight;
		int32 SecondaryDraws = 0;
		/** Damage events from the spread move during the first turn, over all targets. */
		int32 FirstTurnDamageEvents = 0;
		/** The spread user's HP after the run. */
		int32 UserHPAfter = 0;
		FString EventLog;

		FTargetOutcome& For(const uint64 BattlerValue)
		{
			return BattlerValue == AllyBattler ? Ally
				: BattlerValue == OpponentBattler ? OpponentLeft : OpponentRight;
		}

		const FTargetOutcome& For(const uint64 BattlerValue) const
		{
			return BattlerValue == AllyBattler ? Ally
				: BattlerValue == OpponentBattler ? OpponentLeft : OpponentRight;
		}
	};

	/** Builds the Double battle, plays its turns, and reports what the spread move did. */
	bool TryRunSpread(
		const FBattleDefinitionCatalog& Catalog,
		const FSpreadScenario& Scenario,
		FSpreadOutcome& OutOutcome,
		FString& OutError);

	/** Runs one spread scenario and reports a failure with the event log when a check fails. */
	bool CheckSpread(
		FAutomationTestBase& Test,
		const FBattleDefinitionCatalog& Catalog,
		const FSpreadScenario& Scenario,
		TFunctionRef<bool(FAutomationTestBase&, const FSpreadOutcome&)> Expect);
}

#endif

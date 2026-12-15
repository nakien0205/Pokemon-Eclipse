#if WITH_DEV_AUTOMATION_TESTS

// Batch 18b MoveBehavior rows: Outrage, Thrash, and Petal Dance (RampageLock). A first use
// that connects locks the user in for 2-3 turns in all (Condition.Rampage); while locked
// the player's menu offers only that move and no Switch, PP is spent once, and the final
// turn confuses the user. An earlier locked turn that misses, or a locked turn the user
// never acts on, ends the lock without confusion. The harness is
// BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleRampage.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorRampagePrivate
{
	bool IsRampaging(const BattleMoveBehaviorScenarioPrivate::FOutcome& Outcome)
	{
		return Outcome.PlayerVolatiles.Contains(FBattleRampageRules::GetConditionId());
	}

	FMoveId MoveId(const TCHAR* Name)
	{
		FMoveId Id;
		const bool bValid = FMoveId::TryCreate(FName(Name), Id);
		check(bValid);
		return Id;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRampageLockTest,
	"PokemonSolarus.Battle.MoveBehavior.RampageLock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRampageLockTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorRampagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Locked{TEXT("Outrage locks the menu"), TEXT("Move.Outrage")};
	Locked.Opponent = Bulky;
	Locked.PlayerSpareMove = TEXT("Move.Tackle");
	Locked.bPlayerReserve = true;
	Locked.bReadPlayerNextTurn = true;
	Check(*this, Catalog, Locked, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("A connecting first use starts the lock"), IsRampaging(O))
				&& T.TestEqual(TEXT("The first use spends one PP"), O.PlayerMovePPSpent, 1)
				&& T.TestEqual(TEXT("Next turn only Outrage is legal"),
					O.PlayerNextLegalMoves, TArray<FMoveId>{MoveId(TEXT("Move.Outrage"))})
				&& T.TestEqual(TEXT("Next turn only Fight is legal"),
					O.PlayerNextLegalKinds, TArray<EBattleActionKind>{EBattleActionKind::Fight})
				// Tackle, the benched Snorlax, and the Switch, Bag, and Run commands.
				&& T.TestEqual(TEXT("Every other option is RampageLocked"), O.PlayerNextRampageLockedOptions, 5);
		});

	FScenario TwoTurns{TEXT("Outrage for two turns"), TEXT("Move.Outrage")};
	TwoTurns.Opponent = Bulky;
	TwoTurns.Turns = 2;
	Check(*this, Catalog, TwoTurns, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Outrage hits on both turns"), O.DamageEventsByTurn, TArray<int32>{1, 1})
				&& T.TestEqual(TEXT("Only the first use spends PP"), O.PlayerMovePPSpent, 1)
				&& T.TestFalse(TEXT("The lock ends after its rolled length"), IsRampaging(O))
				&& T.TestTrue(TEXT("The final turn confuses the user"), O.bPlayerConfused);
		});
	FScenario ThreeTurnsMid{TEXT("Outrage rolled 3, after turn 2"), TEXT("Move.Outrage")};
	ThreeTurnsMid.Opponent = Bulky;
	ThreeTurnsMid.Turns = 2;
	ThreeTurnsMid.Dice.Rampage = Maximum;
	Check(*this, Catalog, ThreeTurnsMid, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("A 3-turn rampage is still locked after turn 2"), IsRampaging(O))
				&& T.TestFalse(TEXT("The user is not confused yet"), O.bPlayerConfused);
		});
	FScenario ThreeTurns{TEXT("Outrage for three turns"), TEXT("Move.Outrage")};
	ThreeTurns.Opponent = Bulky;
	ThreeTurns.Turns = 3;
	ThreeTurns.Dice.Rampage = Maximum;
	Check(*this, Catalog, ThreeTurns, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Outrage hits on all three turns"),
					O.DamageEventsByTurn, TArray<int32>{1, 1, 1})
				&& T.TestFalse(TEXT("The lock ends"), IsRampaging(O))
				&& T.TestTrue(TEXT("The user is confused"), O.bPlayerConfused);
		});

	FScenario Thrash{TEXT("Thrash locks"), TEXT("Move.Thrash")};
	Thrash.Opponent = Bulky;
	Check(*this, Catalog, Thrash, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Thrash starts the lock"), IsRampaging(O)); });
	FScenario PetalDance{TEXT("Petal Dance locks"), TEXT("Move.PetalDance")};
	PetalDance.Opponent = Bulky;
	Check(*this, Catalog, PetalDance, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Petal Dance starts the lock"), IsRampaging(O)); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRampageDisruptionTest,
	"PokemonSolarus.Battle.MoveBehavior.RampageDisruption",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRampageDisruptionTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorRampagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	// Evasion +6 cuts accuracy 100 to 33: a draw of 0 hits, 99 misses.
	const TArray<FStartStage> Evasive = {{EBattleStat::Evasion, 6}};

	FScenario FirstMiss{TEXT("Outrage misses on its first use"), TEXT("Move.Outrage")};
	FirstMiss.Opponent = Bulky;
	FirstMiss.OpponentStartStages = Evasive;
	FirstMiss.Dice.AccuracyDraws = {99};
	Check(*this, Catalog, FirstMiss, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The move misses"), O.bMissed)
				&& T.TestFalse(TEXT("A first use that misses does not lock"), IsRampaging(O));
		});
	FScenario Immune{TEXT("Thrash into a Ghost"), TEXT("Move.Thrash")};
	Immune.Opponent = Ghost;
	Check(*this, Catalog, Immune, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The Ghost is immune"), O.bImmune)
				&& T.TestFalse(TEXT("An immune target does not start the lock"), IsRampaging(O));
		});

	FScenario EarlyMiss{TEXT("Outrage misses on a non-final turn"), TEXT("Move.Outrage")};
	EarlyMiss.Opponent = Bulky;
	EarlyMiss.OpponentStartStages = Evasive;
	EarlyMiss.Dice.AccuracyDraws = {0, 99};
	EarlyMiss.Dice.Rampage = Maximum;
	EarlyMiss.Turns = 2;
	Check(*this, Catalog, EarlyMiss, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Hit, then miss"), O.DamageEventsByTurn, TArray<int32>{1, 0})
				&& T.TestFalse(TEXT("The miss ends the lock"), IsRampaging(O))
				&& T.TestFalse(TEXT("An early end does not confuse"), O.bPlayerConfused);
		});
	FScenario FinalMiss{TEXT("Outrage misses on its final turn"), TEXT("Move.Outrage")};
	FinalMiss.Opponent = Bulky;
	FinalMiss.OpponentStartStages = Evasive;
	FinalMiss.Dice.AccuracyDraws = {0, 99};
	FinalMiss.Turns = 2;
	Check(*this, Catalog, FinalMiss, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Hit, then miss"), O.DamageEventsByTurn, TArray<int32>{1, 0})
				&& T.TestFalse(TEXT("The lock ends"), IsRampaging(O))
				&& T.TestTrue(TEXT("The final turn still confuses"), O.bPlayerConfused);
		});

	// The faster opponent's Bite misses its flinch on turn 1 and lands it on turn 2.
	FScenario Flinched{TEXT("Outrage flinched on a locked turn"), TEXT("Move.Outrage")};
	Flinched.Player.Speed = 40;
	Flinched.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	Flinched.OpponentMove = TEXT("Move.Bite");
	Flinched.Dice.SecondaryDraws = {99, 0};
	Flinched.Dice.Rampage = Maximum;
	Flinched.Turns = 2;
	Flinched.bResolveLastEndTurn = true;
	Check(*this, Catalog, Flinched, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Outrage lands only on turn 1"), O.DamageEventsByTurn, TArray<int32>{1, 0})
				&& T.TestFalse(TEXT("A locked turn the user never acts on ends the lock"), IsRampaging(O))
				&& T.TestFalse(TEXT("That end does not confuse"), O.bPlayerConfused);
		});
	return true;
}

#endif

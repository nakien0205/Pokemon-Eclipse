#if WITH_DEV_AUTOMATION_TESTS

// Batch 25 MoveBehavior rows, Gen VII rules: Final Gambit and Memento (UserFaintsOnHit) cost the user
// only when they reach their target. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorUserFaintPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	const TCHAR* const FinalGambit = TEXT("Move.FinalGambit");
	const TCHAR* const Memento = TEXT("Move.Memento");

	FScenario Make(const TCHAR* Label, const TCHAR* Move, const FSide& Opponent = Bulky)
	{
		FScenario Scenario{Label, Move};
		Scenario.Opponent = Opponent;
		return Scenario;
	}

	FScenario Missing(FScenario Scenario)
	{
		// Evasion +6 cuts accuracy 100 to 33, so the forced draw of 99 misses.
		Scenario.OpponentStartStages = {{EBattleStat::Evasion, 6}};
		Scenario.Dice.Accuracy = 99;
		return Scenario;
	}

	FScenario Facing(FScenario Scenario, const TCHAR* FasterMove)
	{
		Scenario.OpponentMove = FasterMove;
		Scenario.Opponent.Speed = 200;
		return Scenario;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFinalGambitTest,
	"PokemonSolarus.Battle.MoveBehavior.UserFaint.FinalGambit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFinalGambitTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorUserFaintPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Hit = Make(TEXT("Final Gambit hits"), FinalGambit);
	Hit.PlayerHPDivisor = 3;
	const auto ExpectTrade = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("The target loses the user's HP"), O.TargetHPLost, O.PlayerHPBefore)
			&& T.TestEqual(TEXT("The user faints"), O.PlayerHPAfter, 0)
			&& T.TestEqual(TEXT("Its last Pokemon fainted"), O.BattleOutcome, EBattleOutcome::Defeat);
	};
	Check(*this, Catalog, Hit, ExpectTrade);
	FScenario Damp = Hit;
	Damp.Label = TEXT("Final Gambit against Damp");
	Damp.Opponent = {TEXT("Species.Golduck"), TEXT("Ability.Damp"), 50, 50};
	Check(*this, Catalog, Damp, ExpectTrade);

	const auto ExpectNothing = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("The target loses nothing"), O.TargetHPLost, 0)
			&& T.TestEqual(TEXT("The user keeps its HP"), O.PlayerHPAfter, O.PlayerHPBefore);
	};
	Check(*this, Catalog, Missing(Make(TEXT("Final Gambit misses"), FinalGambit)), ExpectNothing);
	Check(*this, Catalog, Make(TEXT("Final Gambit into a Ghost"), FinalGambit, Ghost), ExpectNothing);
	Check(*this, Catalog, Facing(Make(TEXT("Final Gambit into Protect"), FinalGambit), TEXT("Move.Protect")),
		ExpectNothing);
	Check(*this, Catalog, Facing(Make(TEXT("Final Gambit into a Substitute"), FinalGambit), TEXT("Move.Substitute")),
		[](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The Substitute takes the hit"), O.TargetHPLost, O.TargetMaxHP / 4)
				&& T.TestEqual(TEXT("The user still faints"), O.PlayerHPAfter, 0);
		});
	FScenario Both = Make(TEXT("Final Gambit takes the last Pokemon"), FinalGambit);
	Both.Opponent.CurrentHP = 1;
	Check(*this, Catalog, Both, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Both faint"), O.TargetHPAfter + O.PlayerHPAfter, 0)
				&& T.TestEqual(TEXT("As with Explosion, a simultaneous faint"),
					O.OutcomeCause, EBattleOutcomeCause::SimultaneousFaint);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMementoTest,
	"PokemonSolarus.Battle.MoveBehavior.UserFaint.Memento",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMementoTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorUserFaintPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const auto CheckRow = [this, &Fixture](const FScenario& Scenario, const int32 ExpectedStage, const bool bFaints)
	{
		Check(*this, Fixture.Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(*FString::Printf(TEXT("%s: Attack"), Scenario.Label),
						Stage(O.TargetStages, EBattleStat::Attack), ExpectedStage)
					&& T.TestEqual(*FString::Printf(TEXT("%s: Sp. Atk"), Scenario.Label),
						Stage(O.TargetStages, EBattleStat::SpecialAttack), ExpectedStage)
					&& T.TestEqual(*FString::Printf(TEXT("%s: the user faints"), Scenario.Label),
						O.PlayerHPAfter == 0, bFaints);
			});
	};
	CheckRow(Make(TEXT("Memento hits"), Memento), -2, true);
	FScenario Lowest = Make(TEXT("Memento at the lowest stages"), Memento);
	Lowest.OpponentStartStages = {{EBattleStat::Attack, -6}, {EBattleStat::SpecialAttack, -6}};
	CheckRow(Lowest, -6, true);
	CheckRow(Make(TEXT("Memento into Clear Body"), Memento,
		{TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 50}), 0, true);
	CheckRow(Make(TEXT("Memento against Damp"), Memento,
		{TEXT("Species.Golduck"), TEXT("Ability.Damp"), 50, 50}), -2, true);
	CheckRow(Missing(Make(TEXT("Memento misses"), Memento)), 0, false);
	CheckRow(Facing(Make(TEXT("Memento into Protect"), Memento), TEXT("Move.Protect")), 0, false);
	CheckRow(Facing(Make(TEXT("Memento into a Substitute"), Memento), TEXT("Move.Substitute")), 0, false);
	return true;
}

#endif

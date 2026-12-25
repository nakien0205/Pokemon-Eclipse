#if WITH_DEV_AUTOMATION_TESTS

// Batch 25 MoveBehavior rows, Gen VII rules: Skull Bash raises Defense on the turn it charges and hits
// on the next. The harness is BattleMoveBehaviorPowerTestSupport.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSkullBashTest,
	"PokemonSolarus.Battle.MoveBehavior.SkullBash",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSkullBashTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPowerPrivate;
	const TCHAR* const SkullBash = TEXT("Move.SkullBash");
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const auto CheckTurns = [&](const TCHAR* Label, const int32 Turns, const int32 StartStage,
		const int32 ExpectedStage, const TArray<int32>& ExpectedHits)
	{
		FScenario Scenario{Label, SkullBash};
		Scenario.Player = User;
		Scenario.Opponent = Bulky;
		Scenario.OpponentMove = TEXT("Move.SwordsDance");
		Scenario.Turns = Turns;
		Scenario.PlayerStartStages = {{EBattleStat::Defense, StartStage}};
		Check(*this, Fixture.Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(*FString::Printf(TEXT("%s: Defense"), Label),
						Stage(O.PlayerStages, EBattleStat::Defense), ExpectedStage)
					&& T.TestTrue(*FString::Printf(TEXT("%s: hits by turn"), Label),
						O.DamageEventsByTurn == ExpectedHits)
					&& T.TestEqual(*FString::Printf(TEXT("%s: failures"), Label), O.PlayerMoveFailures, 0)
					&& T.TestEqual(*FString::Printf(TEXT("%s: PP"), Label), O.PlayerMovePPSpent, 1);
			});
	};
	CheckTurns(TEXT("the charging turn"), 1, 0, 1, {0});
	CheckTurns(TEXT("the release does not raise Defense again"), 2, 0, 1, {0, 1});
	CheckTurns(TEXT("Defense already at +6"), 2, 6, 6, {0, 1});
	return CheckPowers(*this, {{TEXT("the release"), SkullBash, 130, [](FScenario& S) { S.Turns = 2; }}});
}

#endif

#if WITH_DEV_AUTOMATION_TESTS

// Batch 17 MoveBehavior rows: Focus Energy puts Condition.FocusEnergy on the user, a
// second use fails, and while the user holds it its critical stage is two higher
// (Gen VII): an ordinary move rolls 1/2 and a high-ratio move always lands a critical
// hit. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorFocusEnergyPrivate
{
	FConditionId FocusEnergyId()
	{
		FConditionId Id;
		const bool bValid = FConditionId::TryCreate(FName(TEXT("Condition.FocusEnergy")), Id);
		check(bValid);
		return Id;
	}

	int32 CountFocusEnergy(const BattleMoveBehaviorScenarioPrivate::FOutcome& Outcome)
	{
		const FConditionId Id = FocusEnergyId();
		return Outcome.PlayerVolatiles.FilterByPredicate(
			[&Id](const FConditionId& Volatile) { return Volatile == Id; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFocusEnergyTest,
	"PokemonSolarus.Battle.MoveBehavior.FocusEnergy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFocusEnergyTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorFocusEnergyPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Focus{TEXT("Focus Energy"), TEXT("Move.FocusEnergy")};
	Check(*this, Catalog, Focus, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Focus Energy gives the user its volatile"), CountFocusEnergy(O), 1)
				&& T.TestEqual(TEXT("A first use does not fail"), O.PlayerMoveFailures, 0);
		});
	FScenario Twice{TEXT("Focus Energy twice"), TEXT("Move.FocusEnergy")};
	Twice.Turns = 2;
	Check(*this, Catalog, Twice, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("A second use fails"), O.PlayerMoveFailures, 1)
				&& T.TestEqual(TEXT("The user still holds one volatile"), CountFocusEnergy(O), 1);
		});

	// Without Focus Energy an ordinary move rolls at stage 1 (1/24).
	FScenario Plain{TEXT("Slam without Focus Energy"), TEXT("Move.Slam")};
	Plain.Opponent = Bulky;
	Check(*this, Catalog, Plain, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("An ordinary move rolls at stage 1"), O.CriticalStage, 1)
				&& T.TestEqual(TEXT("Stage 1 draws from 0..23"), O.CriticalDrawMaximum, int64{23});
		});
	FScenario Focused{TEXT("Focus Energy then Slam"), TEXT("Move.Slam")};
	Focused.PlayerFirstTurnMove = TEXT("Move.FocusEnergy");
	Focused.Turns = 2;
	Focused.Opponent = Bulky;
	Check(*this, Catalog, Focused, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Focus Energy adds two stages"), O.CriticalStage, 3)
				&& T.TestEqual(TEXT("Stage 3 draws from 0..1 (1/2)"), O.CriticalDrawMaximum, int64{1})
				&& T.TestFalse(TEXT("Roll 1 is not a critical hit"), O.bCritical);
		});
	FScenario FocusedSlash{TEXT("Focus Energy then Slash"), TEXT("Move.Slash")};
	FocusedSlash.PlayerFirstTurnMove = TEXT("Move.FocusEnergy");
	FocusedSlash.Turns = 2;
	FocusedSlash.Opponent = Bulky;
	Check(*this, Catalog, FocusedSlash, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("A high-ratio move with Focus Energy reaches the top stage"),
					O.CriticalStage, 4)
				&& T.TestTrue(TEXT("The top stage is always a critical hit"), O.bCritical);
		});
	FScenario FocusedStorm{TEXT("Focus Energy then Storm Throw"), TEXT("Move.StormThrow")};
	FocusedStorm.PlayerFirstTurnMove = TEXT("Move.FocusEnergy");
	FocusedStorm.Turns = 2;
	FocusedStorm.Opponent = Bulky;
	Check(*this, Catalog, FocusedStorm, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("An always-critical move stays critical"), O.bCritical); });
	return true;
}

#endif

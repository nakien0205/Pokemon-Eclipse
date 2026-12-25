#if WITH_DEV_AUTOMATION_TESTS

// Batch 25 MoveBehavior rows, Gen VII rules: Endeavor's HP difference and Psywave's random share of
// the user's level. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorHPDamagePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	const TCHAR* const Endeavor = TEXT("Move.Endeavor");
	const TCHAR* const Psywave = TEXT("Move.Psywave");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorEndeavorTest,
	"PokemonSolarus.Battle.MoveBehavior.HPDamage.Endeavor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorEndeavorTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHPDamagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	FScenario Hit{TEXT("Endeavor from a third of the HP"), Endeavor};
	Hit.PlayerHPDivisor = 3;
	Check(*this, Fixture.Catalog, Hit, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("It deals damage"), O.TargetHPLost > 0)
				&& T.TestEqual(TEXT("The target is left with the user's HP"), O.TargetHPAfter, O.PlayerHPAfter);
		});
	const auto CheckFails = [this, &Fixture](const TCHAR* Label, const int32 PlayerHP, const int32 TargetHP)
	{
		FScenario Scenario{Label, Endeavor};
		Scenario.Player.CurrentHP = PlayerHP;
		Scenario.Opponent.CurrentHP = TargetHP;
		Check(*this, Fixture.Catalog, Scenario, [Label](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(*FString::Printf(TEXT("%s: it fails"), Label), O.PlayerMoveFailures, 1)
					&& T.TestEqual(*FString::Printf(TEXT("%s: no damage"), Label), O.TargetHPLost, 0);
			});
	};
	CheckFails(TEXT("equal HP"), 40, 40);
	CheckFails(TEXT("a target with less HP"), 41, 40);
	FScenario OneHP{TEXT("a difference of 1"), Endeavor};
	OneHP.Player.CurrentHP = 39;
	OneHP.Opponent.CurrentHP = 40;
	Check(*this, Fixture.Catalog, OneHP, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("It deals 1"), O.TargetHPLost, 1);
		});
	FScenario Immune = Hit;
	Immune.Label = TEXT("Endeavor into a Ghost");
	Immune.Opponent = Ghost;
	Check(*this, Fixture.Catalog, Immune, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The Ghost is immune"), O.bImmune)
				&& T.TestEqual(TEXT("The Ghost loses nothing"), O.TargetHPLost, 0);
		});
	FScenario Substitute = Hit;
	Substitute.Label = TEXT("Endeavor into a Substitute");
	Substitute.OpponentMove = TEXT("Move.Substitute");
	Substitute.Opponent.Speed = 200;
	Check(*this, Fixture.Catalog, Substitute, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The Substitute takes the hit"), O.LastUseDamage > 0)
				&& T.TestEqual(TEXT("The target loses only the Substitute's cost"),
					O.TargetHPLost, O.TargetMaxHP / 4);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPsywaveTest,
	"PokemonSolarus.Battle.MoveBehavior.HPDamage.Psywave",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPsywaveTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHPDamagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	struct FRow
	{
		const TCHAR* Label;
		uint32 Percent;
		int32 Level;
		int32 Damage;
	};
	const FRow Rows[] = {
		{TEXT("the lowest roll"), 50, 50, 25},
		{TEXT("a roll that rounds down"), 99, 50, 49},
		{TEXT("the middle roll"), 100, 50, 50},
		{TEXT("the highest roll"), 150, 50, 75},
		{TEXT("never below 1"), 50, 1, 1}};
	for (const FRow& Row : Rows)
	{
		FScenario Scenario{Row.Label, Psywave};
		Scenario.Player.Level = Row.Level;
		Scenario.Dice.OtherDraws = {{TEXT("Rule.Move.PsywavePercent"), Row.Percent}};
		Check(*this, Fixture.Catalog, Scenario, [&Row](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(*FString::Printf(TEXT("%s: damage"), Row.Label), O.TargetHPLost, Row.Damage);
			});
	}
	return true;
}

#endif

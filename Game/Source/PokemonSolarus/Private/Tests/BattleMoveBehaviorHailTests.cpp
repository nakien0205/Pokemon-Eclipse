#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for the Gen VII Hail weather: who its residual damages, how long it
// lasts, how it trades places with other weathers, and the moves whose rules it changes.

#include "Misc/AutomationTest.h"
#include "BattleMoveBehaviorScenarioTestSupport.h"

namespace BattleMoveBehaviorHailPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	inline const FSide IceType = {TEXT("Species.Lapras"), TEXT("Ability.WaterAbsorb"), 50, 50};
	inline const FSide GroundType = {TEXT("Species.Excadrill"), TEXT("Ability.SandForce"), 50, 50};
	inline const FSide MagicGuard = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 50};
	inline const FSide CloudNine = {TEXT("Species.Golduck"), TEXT("Ability.CloudNine"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHailResidualTest,
	"PokemonSolarus.Battle.MoveBehavior.Hail.Residual",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHailResidualTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHailPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckChip = [this, &Catalog](const TCHAR* Label, const FSide& Opponent, const bool bTargetHurt, const bool bPlayerHurt)
	{
		FScenario Scenario{Label, TEXT("Move.Hail")};
		Scenario.Opponent = Opponent;
		Scenario.bResolveLastEndTurn = true;
		Check(*this, Catalog, Scenario, [bTargetHurt, bPlayerHurt](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Target HP lost to hail"), O.TargetHPLost, bTargetHurt ? O.TargetMaxHP / 16 : 0)
					&& T.TestEqual(TEXT("Player HP lost to hail"), O.PlayerHPBefore - O.PlayerHPAfter,
						bPlayerHurt ? O.PlayerMaxHP / 16 : 0);
			});
	};
	CheckChip(TEXT("Hail against a Normal type"), Bulky, true, true);
	CheckChip(TEXT("Hail against a Ground and Steel type"), GroundType, true, true);
	CheckChip(TEXT("Hail against an Ice type"), IceType, false, true);
	CheckChip(TEXT("Hail against Magic Guard"), MagicGuard, false, true);
	CheckChip(TEXT("Cloud Nine suppresses hail"), CloudNine, false, false);

	// The weather damages on the turn it starts and on four more; the sixth turn is clear.
	FScenario Lasts{TEXT("Hail lasts five turns"), TEXT("Move.Harden")};
	Lasts.PlayerFirstTurnMove = TEXT("Move.Hail");
	Lasts.Turns = 7;
	Lasts.bResolveLastEndTurn = true;
	Check(*this, Catalog, Lasts, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Five hits of 1/16"), O.PlayerHPBefore - O.PlayerHPAfter, 5 * (O.PlayerMaxHP / 16));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHailReplacementTest,
	"PokemonSolarus.Battle.MoveBehavior.Hail.Replacement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHailReplacementTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHailPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Again{TEXT("Hail during hail"), TEXT("Move.Hail")};
	Again.Turns = 2;
	Check(*this, Catalog, Again, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("The second Hail fails"), O.PlayerMoveFailures, 1); });

	// The slower opponent's weather move resolves last and stays.
	for (const TCHAR* Weather : {TEXT("Move.RainDance"), TEXT("Move.SunnyDay"), TEXT("Move.Snowscape")})
	{
		FScenario Replaced{Weather, TEXT("Move.Hail")};
		Replaced.OpponentMove = Weather;
		Replaced.bResolveLastEndTurn = true;
		Check(*this, Catalog, Replaced, [](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("The replaced hail deals no damage"), O.TargetHPLost, 0); });
	}

	// A Ground and Steel type is hurt by hail but not by a sandstorm.
	FScenario OverSand{TEXT("Hail replaces a sandstorm"), TEXT("Move.Hail")};
	OverSand.OpponentMove = TEXT("Move.Sandstorm");
	OverSand.Opponent = GroundType;
	OverSand.Opponent.Speed = 200;
	OverSand.bResolveLastEndTurn = true;
	Check(*this, Catalog, OverSand, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Hail damages the Ground type"), O.TargetHPLost, O.TargetMaxHP / 16); });
	FScenario UnderSand = OverSand;
	UnderSand.Label = TEXT("A sandstorm replaces hail");
	UnderSand.Opponent.Speed = 50;
	Check(*this, Catalog, UnderSand, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("The sandstorm spares the Ground type"), O.TargetHPLost, 0); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHailMovesTest,
	"PokemonSolarus.Battle.MoveBehavior.Hail.WeatherDependentMoves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHailMovesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHailPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// The forced accuracy draw misses anything that is still checked.
	const auto CheckBlizzard = [this, &Catalog](const TCHAR* Label, const TCHAR* FirstMove, const FSide& Opponent, const bool bHits)
	{
		FScenario Scenario{Label, TEXT("Move.Blizzard")};
		Scenario.PlayerFirstTurnMove = FirstMove;
		Scenario.Turns = 2;
		Scenario.Opponent = Opponent;
		Scenario.Dice.Accuracy = 99;
		Scenario.Dice.Secondary = 99;
		Check(*this, Catalog, Scenario, [bHits](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Blizzard damages the target"), O.TargetDamageDealt > 0, bHits)
					&& T.TestEqual(TEXT("Blizzard misses"), O.bMissed, !bHits);
			});
	};
	CheckBlizzard(TEXT("Blizzard in hail"), TEXT("Move.Hail"), Bulky, true);
	CheckBlizzard(TEXT("Blizzard in clear weather"), TEXT("Move.Harden"), Bulky, false);
	CheckBlizzard(TEXT("Blizzard in Gen IX snow is unchanged"), TEXT("Move.Snowscape"), Bulky, false);
	CheckBlizzard(TEXT("Blizzard in suppressed hail"), TEXT("Move.Hail"), CloudNine, false);

	// Solar Beam still charges and has half power in hail.
	int32 Damage[2] = {0, 0};
	const TCHAR* FirstMoves[2] = {TEXT("Move.Harden"), TEXT("Move.Hail")};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FScenario SolarBeam{TEXT("Solar Beam"), TEXT("Move.SolarBeam")};
		SolarBeam.PlayerFirstTurnMove = FirstMoves[Index];
		SolarBeam.Opponent = Bulky;
		SolarBeam.Turns = 3;
		Check(*this, Catalog, SolarBeam, [&Damage, Index](FAutomationTestBase& T, const FOutcome& O)
			{
				Damage[Index] = O.TargetDamageDealt;
				return T.TestEqual(TEXT("Solar Beam hits only on its second turn"),
					O.DamageEventsByTurn, TArray<int32>({0, 0, 1}));
			});
	}
	TestTrue(TEXT("Hail halves Solar Beam's power"),
		Damage[1] > 0 && FMath::Abs(Damage[0] - 2 * Damage[1]) <= 3);

	// Aurora Veil needs an icy weather.
	for (const TCHAR* FirstMove : {TEXT("Move.Hail"), TEXT("Move.Harden")})
	{
		const int32 Failures = FCString::Strcmp(FirstMove, TEXT("Move.Hail")) == 0 ? 0 : 1;
		FScenario Veil{FirstMove, TEXT("Move.AuroraVeil")};
		Veil.PlayerFirstTurnMove = FirstMove;
		Veil.Turns = 2;
		Check(*this, Catalog, Veil, [Failures](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Aurora Veil failures"), O.PlayerMoveFailures, Failures); });
	}
	return true;
}

#endif

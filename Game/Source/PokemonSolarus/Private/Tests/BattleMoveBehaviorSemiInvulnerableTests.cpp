#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for Dig and Dive: the two-turn attack, which moves reach a target
// underground or underwater, and what weather and terrain do to it (Gen VII).

#include "Misc/AutomationTest.h"
#include "BattleMoveBehaviorScenarioTestSupport.h"

namespace BattleMoveBehaviorSemiInvulnerablePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	/** A Snorlax that acts first, so its two-turn move has begun when the player acts. */
	inline const FSide FastTarget = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	inline const FSide NoGuardUser = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 100};
	inline const FSide PoisonUser = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 100};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDigDiveTwoTurnTest,
	"PokemonSolarus.Battle.MoveBehavior.SemiInvulnerable.TwoTurnAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDigDiveTwoTurnTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSemiInvulnerablePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	for (const TCHAR* Move : {TEXT("Move.Dig"), TEXT("Move.Dive")})
	{
		FScenario Scenario{Move, Move};
		Scenario.OpponentMove = TEXT("Move.Tackle");
		Scenario.Opponent = Bulky;
		Scenario.Turns = 2;
		Check(*this, Catalog, Scenario, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("It hits on the second turn only"), O.DamageEventsByTurn, TArray<int32>({0, 1}))
					&& T.TestEqual(TEXT("Both turns cost one PP"), O.PlayerMovePPSpent, 1)
					&& T.TestEqual(TEXT("The slower Tackle misses the hidden user"),
						O.PlayerHPAfterTurn[0], O.PlayerHPBefore)
					&& T.TestTrue(TEXT("The user can be hit again once it attacks"),
						O.PlayerHPAfterTurn[1] < O.PlayerHPBefore);
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDigDiveReachTest,
	"PokemonSolarus.Battle.MoveBehavior.SemiInvulnerable.Reach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDigDiveReachTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSemiInvulnerablePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckUnreachable = [this, &Catalog](const TCHAR* Move, const TCHAR* TargetMove)
	{
		FScenario Scenario{TargetMove, Move};
		Scenario.OpponentMove = TargetMove;
		Scenario.Opponent = FastTarget;
		Check(*this, Catalog, Scenario, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("The target is out of reach"), O.bUnreachable)
					&& T.TestEqual(TEXT("It takes no damage"), O.TargetHPLost, 0);
			});
	};
	CheckUnreachable(TEXT("Move.Tackle"), TEXT("Move.Dig"));
	CheckUnreachable(TEXT("Move.Tackle"), TEXT("Move.Dive"));
	CheckUnreachable(TEXT("Move.Surf"), TEXT("Move.Dig"));
	CheckUnreachable(TEXT("Move.Whirlpool"), TEXT("Move.Dig"));
	CheckUnreachable(TEXT("Move.Gust"), TEXT("Move.Dig"));
	CheckUnreachable(TEXT("Move.Earthquake"), TEXT("Move.Dive"));
	CheckUnreachable(TEXT("Move.Earthquake"), TEXT("Move.Fly"));
	CheckUnreachable(TEXT("Move.Surf"), TEXT("Move.Fly"));

	const auto CheckDoubled = [this, &Catalog](const TCHAR* Move, const TCHAR* TargetMove)
	{
		int32 Damage[2] = {0, 0};
		const TCHAR* TargetMoves[2] = {TEXT("Move.FocusEnergy"), TargetMove};
		for (int32 Index = 0; Index < 2; ++Index)
		{
			FScenario Scenario{Move, Move};
			Scenario.OpponentMove = TargetMoves[Index];
			Scenario.Opponent = FastTarget;
			Check(*this, Catalog, Scenario, [&Damage, Index](FAutomationTestBase&, const FOutcome& O)
				{ Damage[Index] = O.TargetHPLost; return true; });
		}
		// The formula's +2 and rounding keep doubled power just below doubled damage.
		TestTrue(*FString::Printf(TEXT("%s has double power against %s (%d, %d)"), Move, TargetMove, Damage[0], Damage[1]),
			Damage[0] > 0 && Damage[1] * 4 >= Damage[0] * 7 && Damage[1] <= Damage[0] * 2);
	};
	CheckDoubled(TEXT("Move.Earthquake"), TEXT("Move.Dig"));
	CheckDoubled(TEXT("Move.Surf"), TEXT("Move.Dive"));
	CheckDoubled(TEXT("Move.Whirlpool"), TEXT("Move.Dive"));

	// The exceptions airborne targets already had hold for the new states too.
	for (const TCHAR* TargetMove : {TEXT("Move.Dig"), TEXT("Move.Dive")})
	{
		FScenario NoGuard{TargetMove, TEXT("Move.Tackle")};
		NoGuard.Player = NoGuardUser;
		NoGuard.OpponentMove = TargetMove;
		NoGuard.Opponent = FastTarget;
		Check(*this, Catalog, NoGuard, [](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestTrue(TEXT("No Guard reaches the target"), O.TargetHPLost > 0); });

		FScenario Toxic{TargetMove, TEXT("Move.Toxic")};
		Toxic.Player = PoisonUser;
		Toxic.OpponentMove = TargetMove;
		Toxic.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
		Check(*this, Catalog, Toxic, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("A Poison type's Toxic reaches the target"),
					O.TargetMajorStatus == FBattleMajorStatusRules::GetToxicId());
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDigDiveFieldTest,
	"PokemonSolarus.Battle.MoveBehavior.SemiInvulnerable.WeatherAndTerrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDigDiveFieldTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSemiInvulnerablePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckChip = [this, &Catalog](const TCHAR* Weather, const TCHAR* TargetMove, const int32 Turns, const int32 Hits)
	{
		FScenario Scenario{TargetMove, Turns > 1 ? TEXT("Move.Harden") : Weather};
		if (Turns > 1) Scenario.PlayerFirstTurnMove = Weather;
		Scenario.OpponentMove = TargetMove;
		Scenario.Opponent = FastTarget;
		Scenario.Turns = Turns;
		Scenario.bResolveLastEndTurn = true;
		Check(*this, Catalog, Scenario, [Hits](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("HP the target lost to the weather"), O.TargetHPLost, Hits * (O.TargetMaxHP / 16)); });
	};
	for (const TCHAR* Weather : {TEXT("Move.Sandstorm"), TEXT("Move.Hail")})
	{
		CheckChip(Weather, TEXT("Move.Dig"), 1, 0);
		CheckChip(Weather, TEXT("Move.Dive"), 1, 0);
		CheckChip(Weather, TEXT("Move.Dig"), 2, 1);  // Back above ground, the weather hurts it.
		CheckChip(Weather, TEXT("Move.Fly"), 1, 1);  // The air gives no shelter.
	}

	// Terrain does not reach a hidden battler either.
	for (const TCHAR* TargetMove : {TEXT("Move.Dig"), TEXT("Move.FocusEnergy")})
	{
		const bool bHeals = FCString::Strcmp(TargetMove, TEXT("Move.FocusEnergy")) == 0;
		FScenario Terrain{TargetMove, TEXT("Move.GrassyTerrain")};
		Terrain.OpponentMove = TargetMove;
		Terrain.Opponent = FastTarget;
		Terrain.OpponentHPDivisor = 2;
		Terrain.bResolveLastEndTurn = true;
		Check(*this, Catalog, Terrain, [bHeals](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Grassy Terrain healing"), -O.TargetHPLost, bHeals ? O.TargetMaxHP / 16 : 0); });
	}
	return true;
}

#endif

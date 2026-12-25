#if WITH_DEV_AUTOMATION_TESTS

// Batch 22a MoveBehavior rows, Gen VII rules: Roost heals half and takes away the user's Flying type
// for the rest of the turn. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorRoostPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Roost = TEXT("Move.Roost");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");

	/** Roost from half HP restores the user to full, so any missing HP is the opponent's later damage. */
	FScenario MakeRoost(const TCHAR* Label, const TCHAR* OpponentMove)
	{
		FScenario S{Label, Roost};
		S.PlayerHPDivisor = 2;
		S.OpponentMove = OpponentMove;
		S.Opponent.Level = 30;
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRoostTest,
	"PokemonSolarus.Battle.MoveBehavior.Roost.Types",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRoostTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRoostPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto ExpectHurt = [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("The roosted user is hit"), O.PlayerHPAfter < O.PlayerMaxHP); };
	const auto ExpectUnhurt = [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("The user has full HP"), O.PlayerHPAfter, O.PlayerMaxHP); };

	Check(*this, Catalog, MakeRoost(TEXT("Roost heals half"), SwordsDance), ExpectUnhurt);
	Check(*this, Catalog, MakeRoost(TEXT("Earthquake after Roost"), Earthquake), ExpectHurt);
	FScenario Before = MakeRoost(TEXT("Earthquake before Roost"), Earthquake);
	Before.Opponent.Speed = 200;
	Check(*this, Catalog, Before, ExpectUnhurt);
	FScenario Full = MakeRoost(TEXT("Roost at full HP keeps Flying"), Earthquake);
	Full.PlayerHPDivisor = 0;
	Check(*this, Catalog, Full, ExpectUnhurt);

	FScenario NextTurn = MakeRoost(TEXT("Flying is back next turn"), Earthquake);
	NextTurn.PlayerSpareMove = SwordsDance;
	NextTurn.PlayerTurnMoves = {Roost, SwordsDance};
	NextTurn.Turns = 2;
	Check(*this, Catalog, NextTurn, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Hit on the turn of Roost"), O.PlayerHPAfterTurn[0] < O.PlayerMaxHP)
				&& T.TestEqual(TEXT("Not hit on the next turn"), O.PlayerHPAfterTurn[1], O.PlayerHPAfterTurn[0])
				&& T.TestFalse(TEXT("The volatile is gone"),
					O.PlayerVolatiles.Contains(FBattleVolatileRules::GetRoostId()));
		});

	// Losing Flying halves the damage of a move that is super effective against it.
	struct FWeakness
	{
		FSide Side;
		const TCHAR* Move;
	};
	const FWeakness Weaknesses[] = {
		{FSide(), TEXT("Move.Thunderbolt")},
		{{TEXT("Species.Dragonite"), TEXT("Ability.InnerFocus"), 50, 100}, TEXT("Move.IceBeam")}};
	for (const FWeakness& Weakness : Weaknesses)
	{
		FScenario Roosted = MakeRoost(Weakness.Move, Weakness.Move);
		Roosted.Player = Weakness.Side;
		Roosted.Dice.Secondary = 99;
		FScenario Flying = Roosted;
		Flying.Move = SwordsDance;
		Flying.PlayerHPDivisor = 0;
		FOutcome Normal;
		FString Error;
		if (!TestTrue(TEXT("The Flying control runs"), TryRun(Catalog, Flying, Normal, Error)))
		{
			return false;
		}
		const int32 FullDamage = Normal.PlayerMaxHP - Normal.PlayerHPAfter;
		Check(*this, Catalog, Roosted, [FullDamage](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("The control took damage and lived"), FullDamage > 0 && FullDamage < O.PlayerMaxHP)
					&& T.TestEqual(TEXT("The roosted user takes half"),
						(O.PlayerMaxHP - O.PlayerHPAfter) * 2, FullDamage);
			});
	}

	for (const bool bRoosts : {true, false})
	{
		FScenario Terrain = MakeRoost(TEXT("Grassy Terrain at the end of the turn"), TEXT("Move.GrassyTerrain"));
		Terrain.Move = bRoosts ? Roost : SwordsDance;
		Terrain.PlayerHPDivisor = 4;
		Terrain.Opponent.Speed = 200;
		Terrain.bResolveLastEndTurn = true;
		Check(*this, Catalog, Terrain, [bRoosts](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Only a roosted user is healed by the terrain"),
					O.PlayerHPAfter - O.PlayerHPAfterTurn[0], bRoosts ? O.PlayerMaxHP / 16 : 0);
			});
	}

	FScenario Copied{TEXT("A transformed user roosts"), TEXT("Move.Transform")};
	Copied.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};
	Copied.PlayerHPDivisor = 2;
	Copied.Opponent = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 30, 50};
	Copied.OpponentTurnMoves = {TEXT("Move.Harden"), Earthquake};
	Copied.OpponentSpareMove = Roost;
	Copied.PlayerTurnMoves = {TEXT("Move.Transform"), Roost};
	Copied.Turns = 2;
	// The copied Speed would tie; paralysis is not copied, so it keeps the opponent slower.
	const FString Gate = FBattleMajorStatusRules::GetParalysisActionGatePurpose().GetName().ToString();
	Copied.OpponentStatus = FBattleMajorStatusRules::GetParalysisId();
	Copied.Dice.OtherDraws = {{*Gate, Maximum}};
	Check(*this, Catalog, Copied, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The user transformed"), O.Forms.CountTransformations(PlayerBattler), 1)
				&& T.TestTrue(TEXT("It roosted before Earthquake"), O.bPlayerMovedFirstLastTurn)
				&& T.TestTrue(TEXT("Earthquake hit it"),
					O.PlayerHPAfter > O.PlayerHPBefore && O.PlayerHPAfter < O.PlayerMaxHP);
		});

	FScenario Levitate = MakeRoost(TEXT("Levitate keeps the user airborne"), Earthquake);
	Levitate.Player = {TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 50, 100};
	Check(*this, Catalog, Levitate, ExpectUnhurt);
	FScenario Balloon = MakeRoost(TEXT("Air Balloon keeps the user airborne"), Earthquake);
	Balloon.Player.HeldItem = TEXT("Item.AirBalloon");
	Check(*this, Catalog, Balloon, ExpectUnhurt);
	return true;
}

#endif

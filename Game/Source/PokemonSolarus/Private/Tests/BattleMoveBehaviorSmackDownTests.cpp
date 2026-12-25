#if WITH_DEV_AUTOMATION_TESTS

// Batch 23b MoveBehavior rows, Gen VII rules: Smack Down brings an airborne target to the ground until
// it leaves the field, and ends its Fly or Bounce. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleForcedGrounding.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorSmackDownPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const SmackDown = TEXT("Move.SmackDown");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const Bounce = TEXT("Move.Bounce");
	inline const FSide User = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};
	inline const FSide Flying = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 100, 50};
	inline const FSide Grounded = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 100, 50};

	FScenario MakeSmack(const TCHAR* Label, const FSide& Target)
	{
		FScenario S{Label, SmackDown};
		S.Player = User;
		S.Opponent = Target;
		S.OpponentMove = SwordsDance;
		S.Dice.DamageRoll = 0;
		return S;
	}

	/** The first turn's move, then Earthquake. */
	FScenario MakeEarthquake(const TCHAR* Label, const FSide& Target, const TCHAR* FirstMove)
	{
		FScenario S = MakeSmack(Label, Target);
		S.Move = Earthquake;
		S.PlayerFirstTurnMove = FirstMove;
		S.Turns = 2;
		return S;
	}

	bool IsSmacked(const FOutcome& O)
	{
		return O.TargetVolatiles.Contains(BattleForcedGrounding::GetSmackDownId());
	}

	bool IsInTheAir(const FOutcome& O)
	{
		return O.TargetVolatiles.Contains(FBattleVolatileRules::GetFlySemiInvulnerableId());
	}

	/** PP the opponent spent on its first move. */
	int32 GetOpponentPPSpent(const FOutcome& O)
	{
		const FBattleMoveSlotState& Slot = O.Forms.Get(OpponentBattler).Moves[0];
		return Slot.MaxPP - Slot.CurrentPP;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSmackDownGroundsTest,
	"PokemonSolarus.Battle.MoveBehavior.SmackDown.Grounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSmackDownGroundsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSmackDownPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FSide Balloon = Flying;
	Balloon.HeldItem = TEXT("Item.AirBalloon");
	struct FTarget { const TCHAR* Label; FSide Side; };
	const FTarget Targets[] = {
		{TEXT("Flying"), Flying},
		{TEXT("Levitate"), {TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 100, 50}},
		{TEXT("Flying with an Air Balloon"), Balloon}};
	for (const FTarget& Target : Targets)
	{
		Check(*this, Catalog, MakeEarthquake(Target.Label, Target.Side, SwordsDance),
			[](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestTrue(TEXT("Earthquake cannot touch it before"), O.bImmune); });
		Check(*this, Catalog, MakeEarthquake(Target.Label, Target.Side, SmackDown),
			[](FAutomationTestBase& T, const FOutcome& O)
			{
				const int32 Formula = 22 * 100 * O.Forms.Get(PlayerBattler).PermanentStats.Attack
					/ O.Forms.Get(OpponentBattler).PermanentStats.Defense / 50 + 2;
				// Fire and Poison are weak to Ground, and Flying no longer counts.
				return T.TestTrue(TEXT("It is held down"), IsSmacked(O))
					&& T.TestEqual(TEXT("Earthquake is exactly super effective"), O.LastUseDamage, Formula * 2);
			});
	}

	const auto ExpectOnlyDamage = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The hit deals damage"), O.LastUseDamage > 0)
			&& T.TestFalse(TEXT("Nothing holds the target"), IsSmacked(O));
	};
	Check(*this, Catalog, MakeSmack(TEXT("A target on the ground"), Grounded), ExpectOnlyDamage);
	FSide Popped = Grounded;
	Popped.HeldItem = TEXT("Item.AirBalloon");
	Check(*this, Catalog, MakeSmack(TEXT("Only an Air Balloon"), Popped), ExpectOnlyDamage);
	FScenario Substitute = MakeSmack(TEXT("Behind a Substitute"), Flying);
	Substitute.OpponentMove = TEXT("Move.Substitute");
	Substitute.Opponent.Speed = 200;
	Check(*this, Catalog, Substitute, ExpectOnlyDamage);
	Substitute.Label = TEXT("Through the last of a Substitute");
	Substitute.Opponent.Level = 10;
	Check(*this, Catalog, Substitute, ExpectOnlyDamage);

	FScenario Left = MakeSmack(TEXT("Gone after a switch"), Flying);
	Left.bOpponentReserve = true;
	Left.OpponentSwitchTurn = 1;
	Left.Turns = 2;
	Check(*this, Catalog, Left, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestFalse(TEXT("Nothing holds it on the bench"), IsSmacked(O)); });

	for (const bool bSmacked : {false, true})
	{
		FScenario Trap = MakeSmack(TEXT("Arena Trap"), Flying);
		Trap.Move = bSmacked ? SmackDown : SwordsDance;
		Trap.Player = {TEXT("Species.Dugtrio"), TEXT("Ability.ArenaTrap"), 50, 100};
		Trap.bOpponentReserve = true;
		Trap.bReadTargetSwitchLegality = true;
		Check(*this, Catalog, Trap, [bSmacked](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("It may leave only from the air"), O.bTargetCanSwitchNextTurn, !bSmacked); });

		FScenario Terrain = MakeSmack(TEXT("Grassy Terrain"), Flying);
		Terrain.Move = bSmacked ? SmackDown : SwordsDance;
		Terrain.OpponentHPDivisor = 2;
		Terrain.OpponentMove = TEXT("Move.GrassyTerrain");
		Terrain.bResolveLastEndTurn = true;
		Check(*this, Catalog, Terrain, [bSmacked](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("The terrain heals it only on the ground"),
					O.TargetHPAfter - O.TargetHPBeforeEndTurn, bSmacked ? O.TargetMaxHP / 16 : 0);
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSmackDownLandsTest,
	"PokemonSolarus.Battle.MoveBehavior.SmackDown.EndsFly",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSmackDownLandsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSmackDownPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FOutcome Plain;
	FString Error;
	if (!TestTrue(TEXT("The control runs"),
		TryRun(Catalog, MakeSmack(TEXT("Control"), Grounded), Plain, Error)))
	{
		return false;
	}
	for (const TCHAR* Move : {Bounce, TEXT("Move.Fly")})
	{
		FScenario Rising = MakeSmack(Move, Grounded);
		Rising.OpponentMove = Move;
		Rising.Opponent.Speed = 200;
		Check(*this, Catalog, Rising, [&Plain](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Normal damage in the air"), O.LastUseDamage, Plain.LastUseDamage)
					&& T.TestFalse(TEXT("It landed"), IsInTheAir(O))
					&& T.TestFalse(TEXT("It no longer charges"),
						O.TargetVolatiles.Contains(FBattleVolatileRules::GetChargingId()))
					&& T.TestTrue(TEXT("It is held down"), IsSmacked(O));
			});

		// The slower opponent is up when the next turn starts, and is hit before it comes down.
		FScenario Falling = MakeSmack(Move, Grounded);
		Falling.OpponentMove = Move;
		Falling.PlayerSpareMove = SwordsDance;
		Falling.PlayerTurnMoves = {SwordsDance, SmackDown};
		Falling.Turns = 2;
		Check(*this, Catalog, Falling, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(TEXT("It landed"), IsInTheAir(O))
					&& T.TestFalse(TEXT("Its attack never comes"), O.bTargetUsedMoveLastTurn)
					&& T.TestEqual(TEXT("The user is unhurt"), O.PlayerHPAfter, O.PlayerMaxHP)
					&& T.TestEqual(TEXT("One use of PP"), GetOpponentPPSpent(O), 1);
			});

		FScenario Again = Falling;
		Again.PlayerTurnMoves = {SwordsDance, SmackDown, SwordsDance, SwordsDance};
		Again.Turns = 4;
		Check(*this, Catalog, Again, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("A later use works"), O.PlayerHPAfterTurn[3] < O.PlayerHPAfterTurn[2])
					&& T.TestEqual(TEXT("Two uses of PP"), GetOpponentPPSpent(O), 2)
					&& T.TestTrue(TEXT("It is still held down"), IsSmacked(O));
			});
		Again.PlayerTurnMoves = {SwordsDance, SmackDown, SwordsDance, SmackDown};
		Check(*this, Catalog, Again, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(TEXT("It landed again"), IsInTheAir(O))
					&& T.TestEqual(TEXT("The user is unhurt"), O.PlayerHPAfter, O.PlayerMaxHP);
			});
	}
	return true;
}

#endif

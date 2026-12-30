#if WITH_DEV_AUTOMATION_TESTS

// Batch 27 MoveBehavior rows, Gen VII rules: Magnet Rise grants Ground immunity (including vs Mold Breaker),
// avoids Arena Trap and Grassy Terrain healing, is allowed with Levitate, fails when grounded or already
// active, is overridden by Ingrain or removed by Smack Down, and expires after 5 turns.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleForcedGrounding.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorMagnetRisePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const MagnetRise = TEXT("Move.MagnetRise");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const SmackDown = TEXT("Move.SmackDown");
	const TCHAR* const Ingrain = TEXT("Move.Ingrain");
	const TCHAR* const Gravity = TEXT("Move.Gravity");
	const TCHAR* const GrassyTerrain = TEXT("Move.GrassyTerrain");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide GroundedUser = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	inline const FSide LevitateUser = {TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 50, 100};
	inline const FSide Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMagnetRiseImmunityTest,
	"PokemonSolarus.Battle.MoveBehavior.MagnetRise.ImmunityAndLevitate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMagnetRiseImmunityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorMagnetRisePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Ground immunity including vs Mold Breaker.
	FScenario MoldBreaker{TEXT("Magnet Rise blocks Mold Breaker Earthquake"), MagnetRise};
	MoldBreaker.Player = GroundedUser;
	MoldBreaker.Opponent = {TEXT("Species.Pinsir"), TEXT("Ability.MoldBreaker"), 50, 50};
	MoldBreaker.OpponentMove = Earthquake;
	MoldBreaker.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, MoldBreaker, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("MagnetRise is active"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()))
			&& T.TestEqual(TEXT("Player took no Earthquake damage through Mold Breaker"), O.PlayerHPAfter, O.PlayerMaxHP);
	});

	// Allowed with Levitate.
	FScenario WithLevitate{TEXT("Magnet Rise allowed with Levitate"), MagnetRise};
	WithLevitate.Player = LevitateUser;
	WithLevitate.Opponent = Opponent;
	Check(*this, Fixture.Catalog, WithLevitate, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Levitate user gains MagnetRise"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()))
			&& T.TestEqual(TEXT("MagnetRise did not fail"), O.PlayerMoveFailures, 0);
	});

	// Avoids Arena Trap and Grassy Terrain healing.
	FScenario ArenaTrap{TEXT("Magnet Rise escapes Arena Trap"), MagnetRise};
	ArenaTrap.Player = GroundedUser;
	ArenaTrap.Opponent = {TEXT("Species.Dugtrio"), TEXT("Ability.ArenaTrap"), 50, 50};
	ArenaTrap.bPlayerReserve = true;
	ArenaTrap.bReadPlayerNextTurn = true;
	Check(*this, Fixture.Catalog, ArenaTrap, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Switch is legal against Arena Trap while floating"),
			O.PlayerNextLegalKinds.Contains(EBattleActionKind::Switch));
	});

	FScenario Terrain{TEXT("Magnet Rise skips Grassy Terrain healing"), MagnetRise};
	Terrain.Player = GroundedUser;
	Terrain.PlayerHPDivisor = 2;
	Terrain.Opponent = Opponent;
	Terrain.OpponentMove = GrassyTerrain;
	Terrain.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Terrain, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Floating user does not heal from Grassy Terrain"), O.PlayerHPAfter, O.PlayerHPBefore);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMagnetRiseRestrictionsTest,
	"PokemonSolarus.Battle.MoveBehavior.MagnetRise.RestrictionsAndExpiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMagnetRiseRestrictionsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorMagnetRisePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Fails when already active.
	FScenario Repeat{TEXT("Repeating Magnet Rise fails"), MagnetRise};
	Repeat.Player = GroundedUser;
	Repeat.Opponent = Opponent;
	Repeat.Turns = 2;
	Check(*this, Fixture.Catalog, Repeat, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second MagnetRise fails"), O.PlayerMoveFailures, 1);
	});

	// Fails when grounded by Ingrain or Smack Down; blocked as GravityBlocked under Gravity.
	FScenario IngrainBlock{TEXT("Ingrain blocks Magnet Rise"), MagnetRise};
	IngrainBlock.Player = GroundedUser;
	IngrainBlock.Opponent = Opponent;
	IngrainBlock.PlayerFirstTurnMove = Ingrain;
	IngrainBlock.Turns = 2;
	Check(*this, Fixture.Catalog, IngrainBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("MagnetRise did not apply under Ingrain"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()));
	});

	FScenario SmackBlock{TEXT("Smack Down blocks Magnet Rise"), MagnetRise};
	SmackBlock.Player = LevitateUser;
	SmackBlock.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	SmackBlock.OpponentTurnMoves = {SmackDown, Harden};
	SmackBlock.Turns = 2;
	Check(*this, Fixture.Catalog, SmackBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Smack Down applied to airborne user"),
			O.PlayerVolatiles.Contains(BattleForcedGrounding::GetSmackDownId()))
			&& T.TestFalse(TEXT("MagnetRise did not apply after Smack Down"),
				O.PlayerVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()));
	});

	FScenario GravityBlock{TEXT("Gravity blocks Magnet Rise"), MagnetRise};
	GravityBlock.Player = GroundedUser;
	GravityBlock.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	GravityBlock.OpponentMove = Gravity;
	GravityBlock.PlayerSpareMove = Harden;
	GravityBlock.bReadPlayerNextTurn = true;
	Check(*this, Fixture.Catalog, GravityBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("MagnetRise marked GravityBlocked"),
			O.PlayerNextGravityBlockedMoves.Contains(MakeDefinitionId<FMoveId>(MagnetRise)));
	});

	// Ingrain after Magnet Rise grounds the user; Smack Down removes Magnet Rise.
	FScenario IngrainAfter{TEXT("Ingrain after Magnet Rise grounds user"), MagnetRise};
	IngrainAfter.Player = GroundedUser;
	IngrainAfter.Opponent = Opponent;
	IngrainAfter.PlayerTurnMoves = {MagnetRise, Ingrain};
	IngrainAfter.OpponentTurnMoves = {Harden, Earthquake};
	IngrainAfter.Turns = 2;
	IngrainAfter.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, IngrainAfter, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Ingrain grounds Magnet Rise user so Earthquake hits"), O.PlayerHPAfter < O.PlayerMaxHP);
	});

	FScenario SmackRemoves{TEXT("Smack Down removes Magnet Rise"), MagnetRise};
	SmackRemoves.Player = GroundedUser;
	SmackRemoves.Opponent = Opponent;
	SmackRemoves.PlayerTurnMoves = {MagnetRise, Harden};
	SmackRemoves.OpponentTurnMoves = {SmackDown};
	SmackRemoves.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, SmackRemoves, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Smack Down removed MagnetRise"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()))
			&& T.TestTrue(TEXT("Smack Down marker applied"), O.PlayerVolatiles.Contains(BattleForcedGrounding::GetSmackDownId()));
	});

	// Expires at the end of turn 5.
	FScenario Expiry4{TEXT("Magnet Rise still active after turn 4"), MagnetRise};
	Expiry4.Player = GroundedUser;
	Expiry4.Opponent = Opponent;
	Expiry4.PlayerTurnMoves = {MagnetRise, Harden};
	Expiry4.Turns = 4;
	Expiry4.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Expiry4, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("MagnetRise persists through end of turn 4"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()));
	});

	FScenario Expiry5 = Expiry4;
	Expiry5.Label = TEXT("Magnet Rise expires after turn 5");
	Expiry5.Turns = 5;
	Check(*this, Fixture.Catalog, Expiry5, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("MagnetRise expired at end of turn 5"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetMagnetRiseId()));
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

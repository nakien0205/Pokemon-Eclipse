#if WITH_DEV_AUTOMATION_TESTS

// Batch 27 MoveBehavior rows, Gen VII rules: Telekinesis makes the target airborne (Ground immunity
// incl. vs Mold Breaker, avoids Arena Trap and Grassy Terrain healing), makes non-OHKO moves always hit,
// does not affect OHKO or semi-invulnerable reach, fails on Diglett/Dugtrio or grounded targets,
// is blocked by Protect/Substitute, is removed by Smack Down, and expires after 3 turns.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleForcedGrounding.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorTelekinesisPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Telekinesis = TEXT("Move.Telekinesis");
	const TCHAR* const ZapCannon = TEXT("Move.ZapCannon");
	const TCHAR* const SheerCold = TEXT("Move.SheerCold");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const SmackDown = TEXT("Move.SmackDown");
	const TCHAR* const Ingrain = TEXT("Move.Ingrain");
	const TCHAR* const Gravity = TEXT("Move.Gravity");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Fly = TEXT("Move.Fly");
	const TCHAR* const GrassyTerrain = TEXT("Move.GrassyTerrain");
	const TCHAR* const DoubleTeam = TEXT("Move.DoubleTeam");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide User = {TEXT("Species.Alakazam"), TEXT("Ability.InnerFocus"), 50, 120};
	inline const FSide Target = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTelekinesisEffectsTest,
	"PokemonSolarus.Battle.MoveBehavior.Telekinesis.EffectsAndAccuracy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTelekinesisEffectsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTelekinesisPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Guaranteed hit for non-OHKO vs +6 evasion and forced worst accuracy draw.
	FScenario AlwaysHit{TEXT("Telekinesis makes Zap Cannon always hit"), ZapCannon};
	AlwaysHit.Player = User;
	AlwaysHit.Opponent = Target;
	AlwaysHit.OpponentStartStages = {{EBattleStat::Evasion, 6}};
	AlwaysHit.PlayerFirstTurnMove = Telekinesis;
	AlwaysHit.Turns = 2;
	AlwaysHit.Dice.Accuracy = 99;
	AlwaysHit.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, AlwaysHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Telekinesis is active"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()))
			&& T.TestFalse(TEXT("Zap Cannon did not miss"), O.bMissed)
			&& T.TestTrue(TEXT("Zap Cannon dealt damage"), O.LastUseDamage > 0);
	});

	// OHKO is NOT guaranteed to hit a Telekinesis target.
	FScenario OhkoMiss{TEXT("Telekinesis does not guarantee OHKO"), SheerCold};
	OhkoMiss.Player = User;
	OhkoMiss.Opponent = Target;
	OhkoMiss.PlayerFirstTurnMove = Telekinesis;
	OhkoMiss.Turns = 2;
	OhkoMiss.Dice.Accuracy = 99;
	Check(*this, Fixture.Catalog, OhkoMiss, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Sheer Cold still misses with worst accuracy draw"), O.bMissed);
	});

	// Does NOT bypass Fly semi-invulnerability.
	FScenario NoBypassFly{TEXT("Telekinesis does not reach Fly"), ZapCannon};
	NoBypassFly.Player = User;
	NoBypassFly.Opponent = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 200};
	NoBypassFly.PlayerTurnMoves = {Telekinesis, ZapCannon};
	NoBypassFly.OpponentTurnMoves = {Harden, Fly};
	NoBypassFly.Turns = 2;
	Check(*this, Fixture.Catalog, NoBypassFly, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Zap Cannon is unreachable against Fly despite Telekinesis"), O.bUnreachable);
	});

	// Ground immunity (incl. Mold Breaker) and Grassy Terrain healing skipped on the target.
	FScenario GroundImmune{TEXT("Telekinesis blocks Mold Breaker Earthquake"), Earthquake};
	GroundImmune.Player = {TEXT("Species.Pinsir"), TEXT("Ability.MoldBreaker"), 50, 120};
	GroundImmune.Opponent = Target;
	GroundImmune.PlayerTurnMoves = {Telekinesis, Earthquake};
	GroundImmune.Turns = 2;
	GroundImmune.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, GroundImmune, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Earthquake is blocked by Telekinesis"), O.bImmune)
			&& T.TestEqual(TEXT("Target took no damage"), O.TargetHPAfter, O.TargetMaxHP);
	});

	FScenario Terrain{TEXT("Telekinesis target skips Grassy Terrain healing"), Telekinesis};
	Terrain.Player = User;
	Terrain.Opponent = Target;
	Terrain.OpponentHPDivisor = 2;
	Terrain.OpponentMove = GrassyTerrain;
	Terrain.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Terrain, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Floating target does not heal from Grassy Terrain"),
			O.TargetHPAfter, O.TargetMaxHP / 2);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTelekinesisRestrictionsTest,
	"PokemonSolarus.Battle.MoveBehavior.Telekinesis.RestrictionsAndExpiry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTelekinesisRestrictionsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTelekinesisPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Diglett and Dugtrio are immune.
	for (const TCHAR* Species : {TEXT("Species.Diglett"), TEXT("Species.Dugtrio")})
	{
		FScenario S{TEXT("Diglett/Dugtrio immune to Telekinesis"), Telekinesis};
		S.Player = User;
		S.Opponent = {Species, TEXT("Ability.ArenaTrap"), 50, 50};
		Check(*this, Fixture.Catalog, S, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Telekinesis is immune"), O.bImmune)
				&& T.TestFalse(TEXT("Telekinesis not applied"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
		});
	}

	// Blocked by Protect and Substitute.
	FScenario ProtectBlock{TEXT("Protect blocks Telekinesis"), Telekinesis};
	ProtectBlock.Player = User;
	ProtectBlock.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	ProtectBlock.OpponentMove = Protect;
	Check(*this, Fixture.Catalog, ProtectBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Protect blocks Telekinesis"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
	});

	FScenario SubBlock{TEXT("Substitute blocks Telekinesis"), Telekinesis};
	SubBlock.Player = User;
	SubBlock.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	SubBlock.OpponentMove = Substitute;
	Check(*this, Fixture.Catalog, SubBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Substitute blocks Telekinesis"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
	});

	// Fails when already active or target is grounded by Ingrain, Smack Down, or Gravity.
	FScenario Repeat{TEXT("Repeating Telekinesis fails"), Telekinesis};
	Repeat.Player = User;
	Repeat.Opponent = Target;
	Repeat.Turns = 2;
	Check(*this, Fixture.Catalog, Repeat, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second Telekinesis fails"), O.PlayerMoveFailures, 1);
	});

	FScenario IngrainBlock{TEXT("Ingrain blocks Telekinesis"), Telekinesis};
	IngrainBlock.Player = User;
	IngrainBlock.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	IngrainBlock.OpponentTurnMoves = {Ingrain, Harden};
	IngrainBlock.Turns = 2;
	Check(*this, Fixture.Catalog, IngrainBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Telekinesis did not apply to Ingrain target"),
			O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
	});

	FScenario SmackBlock{TEXT("Smack Down blocks Telekinesis"), Telekinesis};
	SmackBlock.Player = User;
	SmackBlock.Opponent = {TEXT("Species.Weezing"), TEXT("Ability.Levitate"), 50, 50};
	SmackBlock.PlayerFirstTurnMove = SmackDown;
	SmackBlock.Turns = 2;
	Check(*this, Fixture.Catalog, SmackBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Smack Down applied to airborne target"),
			O.TargetVolatiles.Contains(BattleForcedGrounding::GetSmackDownId()))
			&& T.TestFalse(TEXT("Telekinesis did not apply after Smack Down"),
				O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
	});

	FScenario GravityBlock{TEXT("Gravity blocks Telekinesis"), Telekinesis};
	GravityBlock.Player = User;
	GravityBlock.Opponent = Target;
	GravityBlock.PlayerFirstTurnMove = Gravity;
	GravityBlock.PlayerSpareMove = Harden;
	GravityBlock.bReadPlayerNextTurn = true;
	Check(*this, Fixture.Catalog, GravityBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Telekinesis marked GravityBlocked"),
			O.PlayerNextGravityBlockedMoves.Contains(MakeDefinitionId<FMoveId>(Telekinesis)));
	});

	// Smack Down removes Telekinesis.
	FScenario SmackRemoves{TEXT("Smack Down removes Telekinesis"), SmackDown};
	SmackRemoves.Player = User;
	SmackRemoves.Opponent = Target;
	SmackRemoves.PlayerFirstTurnMove = Telekinesis;
	SmackRemoves.Turns = 2;
	SmackRemoves.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, SmackRemoves, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Smack Down removed Telekinesis"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()))
			&& T.TestTrue(TEXT("Smack Down marker applied"), O.TargetVolatiles.Contains(BattleForcedGrounding::GetSmackDownId()));
	});

	// Expires at the end of turn 3.
	FScenario Expiry2{TEXT("Telekinesis still active after turn 2"), Telekinesis};
	Expiry2.Player = User;
	Expiry2.Opponent = Target;
	Expiry2.PlayerTurnMoves = {Telekinesis, Harden};
	Expiry2.Turns = 2;
	Expiry2.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Expiry2, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Telekinesis persists through end of turn 2"),
			O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
	});

	FScenario Expiry3 = Expiry2;
	Expiry3.Label = TEXT("Telekinesis expires after turn 3");
	Expiry3.Turns = 3;
	Check(*this, Fixture.Catalog, Expiry3, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Telekinesis expired at end of turn 3"),
			O.TargetVolatiles.Contains(FBattleVolatileRules::GetTelekinesisId()));
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

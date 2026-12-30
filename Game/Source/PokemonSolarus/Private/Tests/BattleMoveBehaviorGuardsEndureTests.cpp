#if WITH_DEV_AUTOMATION_TESTS

// Batch 28 MoveBehavior rows, Gen VII rules: Endure, Quick Guard, Wide Guard, and Lucky Chant.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorGuardsEndurePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Endure = TEXT("Move.Endure");
	const TCHAR* const QuickGuard = TEXT("Move.QuickGuard");
	const TCHAR* const WideGuard = TEXT("Move.WideGuard");
	const TCHAR* const LuckyChant = TEXT("Move.LuckyChant");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const QuickAttack = TEXT("Move.QuickAttack");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const Surf = TEXT("Move.Surf");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const Feint = TEXT("Move.Feint");
	const TCHAR* const StormThrow = TEXT("Move.StormThrow");
	const TCHAR* const SheerCold = TEXT("Move.SheerCold");
	const TCHAR* const PinMissile = TEXT("Move.PinMissile");

	inline const FSide SturdySashUser = {TEXT("Species.Skarmory"), TEXT("Ability.Sturdy"), 50, 100, INDEX_NONE, TEXT("Item.FocusSash")};
	inline const FSide NormalUser = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	inline const FSide StrongOpponent = {TEXT("Species.Mewtwo"), TEXT("Ability.Pressure"), 100, 200};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorEndureTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.Endure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorEndureTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorGuardsEndurePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Survives OHKO on a non-Sturdy user.
	FScenario SurvivesOHKO{TEXT("Endure survives OHKO at 1 HP"), Endure, SheerCold};
	SurvivesOHKO.Player = NormalUser;
	SurvivesOHKO.Opponent = {TEXT("Species.Articuno"), TEXT("Ability.Pressure"), 50, 200};
	Check(*this, Fixture.Catalog, SurvivesOHKO, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Survived OHKO at 1 HP"), O.PlayerHPAfter, 1);
	});

	// Survives lethal direct move at 1 HP before Focus Sash and Sturdy.
	FScenario BeforeSashSturdy{TEXT("Endure runs before Focus Sash and Sturdy"), Endure, Surf};
	BeforeSashSturdy.Player = {TEXT("Species.Geodude"), TEXT("Ability.Sturdy"), 50, 100, INDEX_NONE, TEXT("Item.FocusSash")};
	BeforeSashSturdy.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 100, 200};
	Check(*this, Fixture.Catalog, BeforeSashSturdy, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Survived Surf at 1 HP"), O.PlayerHPAfter, 1)
			&& T.TestTrue(TEXT("Focus Sash preserved"), O.bPlayerHoldsItem)
			&& T.TestEqual(TEXT("Sturdy not activated"), O.Abilities.CountActivations(PlayerBattler, TEXT("Ability.Sturdy")), 0);
	});

	// Multi-hit lethal move leaves Endure user at 1 HP across all hits.
	FScenario MultiHit{TEXT("Endure survives multi-hit at 1 HP"), Endure, PinMissile};
	MultiHit.Player = {TEXT("Species.Alakazam"), TEXT("Ability.Synchronize"), 50, 100};
	MultiHit.PlayerHPDivisor = 10;
	MultiHit.Opponent = {TEXT("Species.Beedrill"), TEXT("Ability.Swarm"), 100, 200};
	MultiHit.Dice.MultiHit = 7; // 3 hits
	Check(*this, Fixture.Catalog, MultiHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Survived multi-hit at 1 HP"), O.PlayerHPAfter, 1);
	});

	// Burn residual still KOs at 1 HP.
	FScenario IndirectKO{TEXT("Endure does not prevent burn KO"), Endure, Harden};
	IndirectKO.Player = NormalUser;
	IndirectKO.PlayerHPDivisor = 2;
	IndirectKO.PlayerStatus = FBattleMajorStatusRules::GetBurnId();
	IndirectKO.Opponent = StrongOpponent;
	IndirectKO.OpponentTurnMoves = {Earthquake, Harden};
	IndirectKO.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, IndirectKO, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Endured hit to 1 HP then burn KO'd"), O.PlayerHPAfter, 0);
	});

	// Shares Protect's stall chain: Protect -> Endure fails on nonzero roll.
	FScenario SharedChain{TEXT("Protect then Endure shares stall chain"), Endure, Harden};
	SharedChain.Player = NormalUser;
	SharedChain.PlayerTurnMoves = {Protect, Endure};
	SharedChain.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	SharedChain.Dice.OtherDraws = {{TEXT("Rule.Volatile.Protect.ConsecutiveUse"), 1}};
	SharedChain.Turns = 2;
	Check(*this, Fixture.Catalog, SharedChain, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second stall move failed"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Endure not active"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetEndureId()));
	});

	// Fails when acting last (against faster Protect).
	FScenario ActsLast{TEXT("Endure fails when acting last"), Endure, Protect};
	ActsLast.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	ActsLast.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, ActsLast, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Endure failed acting last"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Endure not active"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetEndureId()));
	});

	// Feint does NOT break Endure.
	FScenario FeintVsEndure{TEXT("Feint does not break Endure"), Endure, Feint};
	FeintVsEndure.Player = {TEXT("Species.Alakazam"), TEXT("Ability.Synchronize"), 10, 100};
	FeintVsEndure.Opponent = StrongOpponent;
	Check(*this, Fixture.Catalog, FeintVsEndure, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Endure survived Feint at 1 HP"), O.PlayerHPAfter, 1);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorQuickAndWideGuardTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.QuickAndWideGuard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorQuickAndWideGuardTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorGuardsEndurePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Quick Guard blocks Quick Attack (+1).
	FScenario QGBlocks{TEXT("Quick Guard blocks Quick Attack"), QuickGuard, QuickAttack};
	QGBlocks.Player = NormalUser;
	QGBlocks.Opponent = StrongOpponent;
	Check(*this, Fixture.Catalog, QGBlocks, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No damage from Quick Attack"), O.PlayerHPAfter, O.PlayerMaxHP)
			&& T.TestEqual(TEXT("Protected event emitted"), O.ProtectedEvents, 1);
	});

	// Quick Guard does NOT block Tackle (0).
	FScenario QGAllowsZero{TEXT("Quick Guard allows priority 0 Tackle"), QuickGuard, Tackle};
	QGAllowsZero.Player = NormalUser;
	QGAllowsZero.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Check(*this, Fixture.Catalog, QGAllowsZero, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Tackle dealt damage through Quick Guard"), O.PlayerHPAfter < O.PlayerMaxHP);
	});

	// Consecutive Quick Guard succeeds without stall roll, but raises Protect chain.
	FScenario QGConsecutive{TEXT("Consecutive Quick Guard succeeds"), QuickGuard, Harden};
	QGConsecutive.Player = NormalUser;
	QGConsecutive.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	QGConsecutive.Dice.OtherDraws = {{TEXT("Rule.Volatile.Protect.ConsecutiveUse"), 2}};
	QGConsecutive.Turns = 2;
	Check(*this, Fixture.Catalog, QGConsecutive, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No Quick Guard failure"), O.PlayerMoveFailures, 0)
			&& T.TestTrue(TEXT("Quick Guard still active"),
				O.PlayerSideConditions.Contains(FBattleFieldSideConditionRules::GetQuickGuardId()));
	});

	FScenario QGThenProtect{TEXT("Quick Guard then Protect shares stall chain"), Protect, Harden};
	QGThenProtect.Player = NormalUser;
	QGThenProtect.PlayerTurnMoves = {QuickGuard, Protect};
	QGThenProtect.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	QGThenProtect.Dice.OtherDraws = {{TEXT("Rule.Volatile.Protect.ConsecutiveUse"), 2}};
	QGThenProtect.Turns = 2;
	Check(*this, Fixture.Catalog, QGThenProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Protect failed using Quick Guard stall chain"), O.PlayerMoveFailures, 1);
	});

	// Quick Guard and Wide Guard fail when acting last (against faster Protect).
	FScenario QGLast{TEXT("Quick Guard fails when acting last"), QuickGuard, Protect};
	QGLast.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	QGLast.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, QGLast, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Quick Guard failed acting last"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Quick Guard not active"),
				O.PlayerSideConditions.Contains(FBattleFieldSideConditionRules::GetQuickGuardId()));
	});

	FScenario WGLast{TEXT("Wide Guard fails when acting last"), WideGuard, Protect};
	WGLast.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	WGLast.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, WGLast, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Wide Guard failed acting last"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Wide Guard not active"),
				O.PlayerSideConditions.Contains(FBattleFieldSideConditionRules::GetWideGuardId()));
	});

	// Wide Guard blocks Surf (spread) in Single.
	FScenario WGBlocks{TEXT("Wide Guard blocks Surf"), WideGuard, Surf};
	WGBlocks.Player = NormalUser;
	WGBlocks.Opponent = StrongOpponent;
	Check(*this, Fixture.Catalog, WGBlocks, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No damage from Surf"), O.PlayerHPAfter, O.PlayerMaxHP)
			&& T.TestEqual(TEXT("Protected event emitted"), O.ProtectedEvents, 1);
	});

	// Wide Guard does NOT block single-target Tackle.
	FScenario WGAllowsSingle{TEXT("Wide Guard allows Tackle"), WideGuard, Tackle};
	WGAllowsSingle.Player = NormalUser;
	WGAllowsSingle.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Check(*this, Fixture.Catalog, WGAllowsSingle, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Tackle dealt damage through Wide Guard"), O.PlayerHPAfter < O.PlayerMaxHP);
	});

	// Feint breaks Wide Guard in Doubles so slower ally's Surf hits.
	FSpreadScenario FeintBreaksWG{TEXT("Feint breaks Wide Guard in Doubles"), Feint};
	FeintBreaksWG.User = {TEXT("Species.Hitmonlee"), TEXT("Ability.Limber"), 50, 200};
	FeintBreaksWG.Others = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	FeintBreaksWG.Actions = {
		{AllyBattler, Surf, 100, EBattlePosition::Left},
		{OpponentBattler, WideGuard, 50, EBattlePosition::Left},
		{OpponentRightBattler, Harden, 50, EBattlePosition::Left}
	};
	CheckSpread(*this, Fixture.Catalog, FeintBreaksWG, [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		return T.TestTrue(TEXT("OpponentRight took Surf damage after Feint broke Wide Guard"),
			O.OpponentRight.HPLost > 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorLuckyChantTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.LuckyChant",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorLuckyChantTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorGuardsEndurePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Blocks forced crit and AlwaysCritical Storm Throw; expires at end of turn 5.
	FScenario BlocksCrit{TEXT("Lucky Chant blocks Storm Throw crit"), LuckyChant, StormThrow};
	BlocksCrit.Player = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 200};
	BlocksCrit.Opponent = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 50};
	BlocksCrit.Dice.Critical = 0;
	Check(*this, Fixture.Catalog, BlocksCrit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Lucky Chant side condition active"),
			O.PlayerSideConditions.Contains(FBattleFieldSideConditionRules::GetLuckyChantId()));
	});

	// Compare Storm Throw damage with vs without Lucky Chant (crit is 1.5x).
	FOutcome WithLC;
	FOutcome WithoutLC;
	FString Error;
	FScenario WithLucky{TEXT("Storm Throw vs Lucky Chant"), LuckyChant, StormThrow};
	WithLucky.Player = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 200};
	WithLucky.Opponent = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 50};
	WithLucky.Dice.DamageRoll = 0;

	FScenario WithoutLucky{TEXT("Storm Throw without Lucky Chant"), Harden, StormThrow};
	WithoutLucky.Player = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 200};
	WithoutLucky.Opponent = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 50};
	WithoutLucky.Dice.DamageRoll = 0;

	if (!TryRun(Fixture.Catalog, WithLucky, WithLC, Error)
		|| !TryRun(Fixture.Catalog, WithoutLucky, WithoutLC, Error))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("Lucky Chant reduces Storm Throw damage by preventing crit"),
		WithLC.PlayerHPAfter > WithoutLC.PlayerHPAfter);

	// Infiltrator does not bypass Lucky Chant.
	FOutcome WithLCInfiltrator;
	FOutcome WithoutLCInfiltrator;
	FScenario LCInf{TEXT("Infiltrator Storm Throw vs Lucky Chant"), LuckyChant, StormThrow};
	LCInf.Player = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 200};
	LCInf.Opponent = {TEXT("Species.Golbat"), TEXT("Ability.Infiltrator"), 50, 50};
	LCInf.Dice.DamageRoll = 0;
	FScenario NoLCInf{TEXT("Infiltrator Storm Throw without Lucky Chant"), Harden, StormThrow};
	NoLCInf.Player = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 200};
	NoLCInf.Opponent = {TEXT("Species.Golbat"), TEXT("Ability.Infiltrator"), 50, 50};
	NoLCInf.Dice.DamageRoll = 0;
	if (!TryRun(Fixture.Catalog, LCInf, WithLCInfiltrator, Error)
		|| !TryRun(Fixture.Catalog, NoLCInf, WithoutLCInfiltrator, Error))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("Infiltrator does not bypass Lucky Chant"),
		WithLCInfiltrator.PlayerHPAfter > WithoutLCInfiltrator.PlayerHPAfter);

	// Mold Breaker does not bypass Lucky Chant.
	FOutcome WithLCMoldBreaker;
	FOutcome WithoutLCMoldBreaker;
	const FSide MoldBreakerUser = {TEXT("Species.Pinsir"), TEXT("Ability.MoldBreaker"), 50, 50};
	LCInf.Label = TEXT("Mold Breaker Storm Throw vs Lucky Chant");
	LCInf.Opponent = MoldBreakerUser;
	NoLCInf.Label = TEXT("Mold Breaker Storm Throw without Lucky Chant");
	NoLCInf.Opponent = MoldBreakerUser;
	if (!TryRun(Fixture.Catalog, LCInf, WithLCMoldBreaker, Error)
		|| !TryRun(Fixture.Catalog, NoLCInf, WithoutLCMoldBreaker, Error))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("Mold Breaker does not bypass Lucky Chant"),
		WithLCMoldBreaker.PlayerHPAfter > WithoutLCMoldBreaker.PlayerHPAfter);

	// Expires after 5 turns.
	FScenario Expires{TEXT("Lucky Chant expires at end of turn 5"), LuckyChant, Harden};
	Expires.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Expires.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Expires.PlayerTurnMoves = {LuckyChant, Harden};
	Expires.Turns = 5;
	Expires.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Expires, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Lucky Chant expired after turn 5"),
			O.PlayerSideConditions.Contains(FBattleFieldSideConditionRules::GetLuckyChantId()));
	});

	// Repeat use while active fails.
	FScenario Repeat{TEXT("Repeating Lucky Chant while active fails"), LuckyChant, Harden};
	Repeat.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Repeat.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Repeat.Turns = 2;
	Check(*this, Fixture.Catalog, Repeat, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second Lucky Chant failed"), O.PlayerMoveFailures, 1);
	});
	return true;
}

#endif

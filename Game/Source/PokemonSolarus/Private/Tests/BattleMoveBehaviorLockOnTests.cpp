#if WITH_DEV_AUTOMATION_TESTS

// Batch 27 MoveBehavior rows, Gen VII rules: Lock-On and Mind Reader store Condition.LockOn on the
// user targeting the selected opponent, guarantee hits (including Fly/Dig/Dive and equal-level OHKO,
// still blocked by higher-level OHKO immunity, Sturdy, and Ice vs Sheer Cold), are blocked by Protect
// and Substitute, fail when already active, expire after the end of next turn, clear when either user
// or target switches out, and only guarantee hits against the locked opponent in Doubles.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleHitControl.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorLockOnPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const LockOn = TEXT("Move.LockOn");
	const TCHAR* const MindReader = TEXT("Move.MindReader");
	const TCHAR* const ZapCannon = TEXT("Move.ZapCannon");
	const TCHAR* const SheerCold = TEXT("Move.SheerCold");
	const TCHAR* const Fissure = TEXT("Move.Fissure");
	const TCHAR* const Fly = TEXT("Move.Fly");
	const TCHAR* const Dig = TEXT("Move.Dig");
	const TCHAR* const Dive = TEXT("Move.Dive");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide User = {TEXT("Species.Alakazam"), TEXT("Ability.InnerFocus"), 50, 120};
	inline const FSide Target = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorLockOnGuaranteeTest,
	"PokemonSolarus.Battle.MoveBehavior.LockOn.GuaranteeAndReach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorLockOnGuaranteeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorLockOnPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Lock-On and Mind Reader guarantee hit next turn against +6 evasion and worst accuracy draw.
	for (const TCHAR* LockMove : {LockOn, MindReader})
	{
		FScenario S{TEXT("Lock-On/Mind Reader guarantees hit"), ZapCannon};
		S.Player = User;
		S.Opponent = Target;
		S.OpponentStartStages = {{EBattleStat::Evasion, 6}};
		S.PlayerFirstTurnMove = LockMove;
		S.Turns = 2;
		S.Dice.Accuracy = 99;
		S.Dice.DamageRoll = 0;
		Check(*this, Fixture.Catalog, S, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Condition.LockOn active on user"),
				O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLockOnId()))
				&& T.TestFalse(TEXT("Attack did not miss"), O.bMissed)
				&& T.TestTrue(TEXT("Attack dealt damage"), O.LastUseDamage > 0);
		});
	}

	// Reaches Fly, Dig, and Dive semi-invulnerable targets.
	for (const TCHAR* HideMove : {Fly, Dig, Dive})
	{
		FScenario Reach{TEXT("Lock-On reaches semi-invulnerable target"), ZapCannon};
		Reach.Player = User;
		Reach.Opponent = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 200};
		Reach.PlayerTurnMoves = {LockOn, ZapCannon};
		Reach.OpponentTurnMoves = {Harden, HideMove};
		Reach.Turns = 2;
		Reach.Dice.Accuracy = 99;
		Reach.Dice.DamageRoll = 0;
		Check(*this, Fixture.Catalog, Reach, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Attack reached semi-invulnerable target"), O.bUnreachable)
				&& T.TestFalse(TEXT("Attack hit"), O.bMissed)
				&& T.TestTrue(TEXT("Attack dealt damage"), O.LastUseDamage > 0);
		});
	}

	// OHKO: equal-level hits; higher-level target is still Immune; Sturdy still Immune.
	FScenario OhkoEqual{TEXT("Lock-On + Fissure hits equal-level target"), Fissure};
	OhkoEqual.Player = User;
	OhkoEqual.Opponent = Target;
	OhkoEqual.PlayerFirstTurnMove = LockOn;
	OhkoEqual.Turns = 2;
	OhkoEqual.Dice.Accuracy = 99;
	Check(*this, Fixture.Catalog, OhkoEqual, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Equal-level OHKO hit with Lock-On"), O.bMissed)
			&& T.TestEqual(TEXT("Target fainted"), O.TargetHPAfter, 0);
	});

	FScenario OhkoHigher = OhkoEqual;
	OhkoHigher.Label = TEXT("Lock-On + Fissure still blocked vs higher-level target");
	OhkoHigher.Opponent.Level = 60;
	Check(*this, Fixture.Catalog, OhkoHigher, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Higher-level target immune to OHKO even with Lock-On"), O.bImmune)
			&& T.TestEqual(TEXT("Target undamaged"), O.TargetHPAfter, O.TargetMaxHP);
	});

	FScenario OhkoSturdy = OhkoEqual;
	OhkoSturdy.Label = TEXT("Lock-On + Sheer Cold blocked by Sturdy");
	OhkoSturdy.Move = SheerCold;
	OhkoSturdy.Opponent = {TEXT("Species.Golem"), TEXT("Ability.Sturdy"), 50, 50};
	Check(*this, Fixture.Catalog, OhkoSturdy, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Sturdy blocks OHKO even with Lock-On"), O.bImmune);
	});

	FScenario OhkoIce = OhkoEqual;
	OhkoIce.Label = TEXT("Lock-On + Sheer Cold blocked by Ice type");
	OhkoIce.Move = SheerCold;
	OhkoIce.Opponent = {TEXT("Species.Dewgong"), TEXT("Ability.ThickFat"), 50, 50};
	Check(*this, Fixture.Catalog, OhkoIce, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Ice type immune to Sheer Cold even with Lock-On"), O.bImmune);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorLockOnLifecycleTest,
	"PokemonSolarus.Battle.MoveBehavior.LockOn.LifecycleAndDoubles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorLockOnLifecycleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorLockOnPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Blocked by Protect and Substitute.
	FScenario ProtBlock{TEXT("Protect blocks Lock-On"), LockOn};
	ProtBlock.Player = User;
	ProtBlock.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	ProtBlock.OpponentMove = Protect;
	Check(*this, Fixture.Catalog, ProtBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Lock-On blocked by Protect"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLockOnId()));
	});

	FScenario SubBlock{TEXT("Substitute blocks Lock-On"), LockOn};
	SubBlock.Player = User;
	SubBlock.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	SubBlock.OpponentMove = Substitute;
	Check(*this, Fixture.Catalog, SubBlock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Lock-On blocked by Substitute"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLockOnId()));
	});

	// Turn 2 Protect still blocks attack after Lock-On.
	FScenario Turn2Prot{TEXT("Lock-On does not bypass Protect on turn 2"), ZapCannon};
	Turn2Prot.Player = User;
	Turn2Prot.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Turn2Prot.PlayerTurnMoves = {LockOn, ZapCannon};
	Turn2Prot.OpponentTurnMoves = {Harden, Protect};
	Turn2Prot.Turns = 2;
	Check(*this, Fixture.Catalog, Turn2Prot, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Protect blocked Zap Cannon despite Lock-On"), O.TargetHPAfter, O.TargetMaxHP);
	});

	// Repeating Lock-On/Mind Reader while active fails; expires at end of next turn.
	FScenario Repeat{TEXT("Repeating Lock-On fails"), LockOn};
	Repeat.Player = User;
	Repeat.Opponent = Target;
	Repeat.Turns = 2;
	Check(*this, Fixture.Catalog, Repeat, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second Lock-On fails while active"), O.PlayerMoveFailures, 1);
	});

	FScenario Expiry1{TEXT("Lock-On persists through end of turn 1"), LockOn};
	Expiry1.Player = User;
	Expiry1.Opponent = Target;
	Expiry1.Turns = 1;
	Expiry1.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Expiry1, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Lock-On stays active after turn 1 end-of-turn"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLockOnId()));
	});

	FScenario Expiry2{TEXT("Lock-On expires at end of turn 2"), LockOn};
	Expiry2.Player = User;
	Expiry2.Opponent = Target;
	Expiry2.PlayerTurnMoves = {LockOn, Harden};
	Expiry2.Turns = 2;
	Expiry2.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, Expiry2, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Lock-On expired at end of turn 2"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLockOnId()));
	});

	// Clears when target switches out or user switches out.
	FScenario TargetSwitch{TEXT("Lock-On clears when locked target switches out"), LockOn};
	TargetSwitch.Player = User;
	TargetSwitch.Opponent = Target;
	TargetSwitch.bOpponentReserve = true;
	TargetSwitch.OpponentSwitchTurn = 1;
	TargetSwitch.PlayerTurnMoves = {LockOn, Harden};
	TargetSwitch.Turns = 2;
	Check(*this, Fixture.Catalog, TargetSwitch, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Lock-On cleared after target left field"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLockOnId()));
	});

	FScenario UserSwitch{TEXT("Lock-On clears when user switches out"), LockOn};
	UserSwitch.Player = User;
	UserSwitch.Opponent = Target;
	UserSwitch.bPlayerReserve = true;
	UserSwitch.PlayerSwitchTurn = 1;
	UserSwitch.Turns = 2;
	Check(*this, Fixture.Catalog, UserSwitch, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Alakazam = O.Forms.Get(PlayerBattler);
		return T.TestFalse(TEXT("Lock-On cleared after user left field"),
			Alakazam.Volatiles.ContainsByPredicate([](const FBattleConditionState& C)
				{ return C.ConditionId == FBattleVolatileRules::GetLockOnId(); }));
	});

	// In Doubles, Lock-On only locks onto the chosen opponent (not its partner).
	FSpreadScenario DoublesLock{TEXT("Doubles Lock-On only targets chosen opponent"), LockOn};
	DoublesLock.User = User;
	DoublesLock.Others = Target;
	DoublesLock.UserTarget = EBattlePosition::Left;
	DoublesLock.Turns = 1;
	CheckSpread(*this, Fixture.Catalog, DoublesLock, [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		const FBattleBattlerState& Alakazam = O.Forms.Get(PlayerBattler);
		return T.TestTrue(TEXT("Locked onto left opponent"),
			BattleHitControl::IsLockedOnto(Alakazam, MakeNumericId<FBattlerId>(OpponentBattler)))
			&& T.TestFalse(TEXT("Not locked onto right opponent"),
				BattleHitControl::IsLockedOnto(Alakazam, MakeNumericId<FBattlerId>(OpponentRightBattler)));
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

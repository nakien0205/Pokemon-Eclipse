#if WITH_DEV_AUTOMATION_TESTS

// Batch 29 MoveBehavior rows, Gen VII rules: Uproar and Snore.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorUproarSnorePrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Uproar = TEXT("Move.Uproar");
	const TCHAR* const Snore = TEXT("Move.Snore");
	const TCHAR* const Rest = TEXT("Move.Rest");
	const TCHAR* const Hypnosis = TEXT("Move.Hypnosis");
	const TCHAR* const Yawn = TEXT("Move.Yawn");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const Headbutt = TEXT("Move.Headbutt");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Whirlwind = TEXT("Move.Whirlwind");

	inline const FSide NormalUser = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	inline const FSide BulkyTarget = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	inline const FSide SoundproofTarget = {TEXT("Species.Electrode"), TEXT("Ability.Soundproof"), 50, 50};
	inline const FSide GhostTarget = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorUproarSnoreTest,
	"PokemonSolarus.Battle.MoveBehavior.SleepAndCountdowns.UproarAndSnore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorUproarSnoreTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorUproarSnorePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Uproar locks user for 3 turns (spends 1 PP total), wakes sleeping target on turn 1,
	// unlocks on turn 4 with NO confusion, and blocks Rest while active.
	FScenario UproarLock{TEXT("Uproar locks 3 turns and wakes target"), Uproar, Rest};
	UproarLock.Player = NormalUser;
	UproarLock.PlayerSpareMove = Tackle;
	UproarLock.bPlayerReserve = true;
	UproarLock.Opponent = BulkyTarget;
	UproarLock.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
	UproarLock.bReadPlayerNextTurn = true;
	Check(*this, Fixture.Catalog, UproarLock, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Uproar active"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetUproarId()))
			&& T.TestFalse(TEXT("Target woken up"), O.TargetMajorStatus.IsValid())
			&& T.TestEqual(TEXT("Only Uproar legal on turn 2"), O.PlayerNextLegalMoves.Num(), 1)
			&& T.TestTrue(TEXT("Other options RampageLocked"), O.PlayerNextRampageLockedOptions > 0);
	});

	FScenario UproarFullCycle{TEXT("Uproar finishes after 3 turns without confusion"), Uproar, Harden};
	UproarFullCycle.Player = NormalUser;
	UproarFullCycle.PlayerSpareMove = Tackle;
	UproarFullCycle.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 100, 50};
	UproarFullCycle.Turns = 3;
	UproarFullCycle.bResolveLastEndTurn = true;
	UproarFullCycle.bReadPlayerNextTurn = true;
	Check(*this, Fixture.Catalog, UproarFullCycle, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Uproar ended after 3 turns"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetUproarId()))
			&& T.TestFalse(TEXT("No confusion after Uproar"), O.bPlayerConfused)
			&& T.TestEqual(TEXT("Spent only 1 PP"), O.PlayerMovePPSpent, 1)
			&& T.TestEqual(TEXT("Both moves legal on turn 4"), O.PlayerNextLegalMoves.Num(), 2);
	});

	// Uproar blocks Hypnosis while active.
	FScenario UproarBlocksHypnosis{TEXT("Uproar blocks Hypnosis"), Uproar, Hypnosis};
	UproarBlocksHypnosis.Player = NormalUser;
	UproarBlocksHypnosis.Opponent = BulkyTarget;
	Check(*this, Fixture.Catalog, UproarBlocksHypnosis, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Uproar active"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetUproarId()))
			&& T.TestFalse(TEXT("Hypnosis blocked"), O.PlayerMajorStatus.IsValid());
	});

	// Yawn still makes a battler drowsy during an uproar; only falling asleep is blocked.
	FScenario YawnDuringUproar{TEXT("Yawn lands during Uproar"), Uproar, Yawn};
	YawnDuringUproar.Player = NormalUser;
	YawnDuringUproar.Opponent = BulkyTarget;
	Check(*this, Fixture.Catalog, YawnDuringUproar, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Player drowsy"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetYawnId()));
	});

	FScenario YawnSleepBlocked{TEXT("Uproar stops the sleep Yawn brings"), Uproar, Yawn};
	YawnSleepBlocked.Player = NormalUser;
	YawnSleepBlocked.Opponent = BulkyTarget;
	YawnSleepBlocked.OpponentTurnMoves = {Yawn, Harden};
	YawnSleepBlocked.Turns = 2;
	YawnSleepBlocked.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, YawnSleepBlocked, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Yawn expired"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetYawnId()))
			&& T.TestFalse(TEXT("Player still awake"), O.PlayerMajorStatus.IsValid());
	});

	// A sleeper dragged in after the Uproar was used sleeps on: the end of the turn wakes nobody.
	FSpreadScenario SleeperDraggedIn{TEXT("Uproar wakes nobody at the end of the turn"), Uproar};
	SleeperDraggedIn.User = NormalUser;
	SleeperDraggedIn.Actions = {{AllyBattler, Whirlwind}};
	SleeperDraggedIn.bReserves = true;
	SleeperDraggedIn.OpponentBenchStatus = FBattleMajorStatusRules::GetSleepId();
	SleeperDraggedIn.bResolveLastEndTurn = true;
	CheckSpread(*this, Fixture.Catalog, SleeperDraggedIn, [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		const FConditionId SleepId = FBattleMajorStatusRules::GetSleepId();
		return T.TestTrue(TEXT("Uproar active"), O.Forms.Get(PlayerBattler).Volatiles.ContainsByPredicate(
				[](const FBattleConditionState& Condition)
				{ return Condition.ConditionId == FBattleVolatileRules::GetUproarId(); }))
			&& T.TestEqual(TEXT("A sleeper was dragged in"), O.SwitchEvents, 1)
			&& T.TestEqual(TEXT("First bench battler asleep"),
				O.Forms.Get(OpponentBenchBattlers[0]).MajorStatusId, SleepId)
			&& T.TestEqual(TEXT("Second bench battler asleep"),
				O.Forms.Get(OpponentBenchBattlers[1]).MajorStatusId, SleepId);
	});

	// Soundproof target blocks turn-1 Uproar start.
	FScenario UproarSoundproof{TEXT("Soundproof blocks Uproar"), Uproar, Harden};
	UproarSoundproof.Player = NormalUser;
	UproarSoundproof.Opponent = SoundproofTarget;
	Check(*this, Fixture.Catalog, UproarSoundproof, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Soundproof immune"), O.bImmune)
			&& T.TestFalse(TEXT("No Uproar lock started"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetUproarId()));
	});

	// Flinching on turn 2 ends the Uproar lock at EndTurn order 28.
	FScenario UproarFlinchEnds{TEXT("Flinch ends Uproar lock"), Uproar, Harden};
	UproarFlinchEnds.Player = NormalUser;
	UproarFlinchEnds.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	UproarFlinchEnds.OpponentTurnMoves = {Harden, Headbutt};
	UproarFlinchEnds.Dice.Secondary = 0;
	UproarFlinchEnds.Turns = 2;
	UproarFlinchEnds.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, UproarFlinchEnds, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Uproar ended when interrupted"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetUproarId()));
	});

	// Snore fails when awake (spends 1 PP, no damage).
	FScenario SnoreAwake{TEXT("Snore fails when awake"), Snore, Harden};
	SnoreAwake.Player = NormalUser;
	SnoreAwake.Opponent = BulkyTarget;
	Check(*this, Fixture.Catalog, SnoreAwake, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Snore failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("No damage"), O.TargetDamageDealt, 0)
			&& T.TestEqual(TEXT("Spent 1 PP"), O.PlayerMovePPSpent, 1);
	});

	// Snore succeeds while asleep, can flinch, and bypasses Substitute.
	FScenario SnoreAsleep{TEXT("Snore hits and flinches while asleep"), Snore, Harden};
	SnoreAsleep.Player = NormalUser;
	SnoreAsleep.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	SnoreAsleep.Opponent = BulkyTarget;
	SnoreAsleep.Dice.Secondary = 0;
	Check(*this, Fixture.Catalog, SnoreAsleep, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Dealt damage while asleep"), O.TargetDamageDealt > 0)
			&& T.TestTrue(TEXT("Target flinched"), O.bTargetFlinched)
			&& T.TestEqual(TEXT("Player still asleep"), O.PlayerMajorStatus, FBattleMajorStatusRules::GetSleepId());
	});

	FScenario SnoreBypassSub{TEXT("Snore bypasses Substitute"), Snore, Substitute};
	SnoreBypassSub.Player = NormalUser;
	SnoreBypassSub.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	SnoreBypassSub.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Check(*this, Fixture.Catalog, SnoreBypassSub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Target lost HP behind Sub"), O.TargetHPLost > 0);
	});

	// Snore blocked by Protect, Soundproof, and Ghost type immunity.
	FScenario SnoreProtect{TEXT("Snore blocked by Protect"), Snore, Protect};
	SnoreProtect.Player = NormalUser;
	SnoreProtect.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	SnoreProtect.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Check(*this, Fixture.Catalog, SnoreProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No damage through Protect"), O.TargetDamageDealt, 0);
	});

	FScenario SnoreSoundproof{TEXT("Snore blocked by Soundproof"), Snore, Harden};
	SnoreSoundproof.Player = NormalUser;
	SnoreSoundproof.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	SnoreSoundproof.Opponent = SoundproofTarget;
	Check(*this, Fixture.Catalog, SnoreSoundproof, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Soundproof immune"), O.bImmune)
			&& T.TestEqual(TEXT("No damage"), O.TargetDamageDealt, 0);
	});

	FScenario SnoreGhost{TEXT("Ghost immune to Snore"), Snore, Harden};
	SnoreGhost.Player = NormalUser;
	SnoreGhost.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	SnoreGhost.Opponent = GhostTarget;
	Check(*this, Fixture.Catalog, SnoreGhost, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Ghost immune"), O.bImmune)
			&& T.TestEqual(TEXT("No damage"), O.TargetDamageDealt, 0);
	});

	// Snore fails on the turn the user wakes up naturally (sleep timer seeded to 3 -> 2 asleep turns, wakes on turn 3).
	FScenario SnoreOnWake{TEXT("Snore fails on wake-up turn"), Snore, Harden};
	SnoreOnWake.Player = NormalUser;
	SnoreOnWake.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	SnoreOnWake.Opponent = BulkyTarget;
	SnoreOnWake.Turns = 3;
	Check(*this, Fixture.Catalog, SnoreOnWake, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Player awake on turn 3"), O.PlayerMajorStatus.IsValid())
			&& T.TestEqual(TEXT("Snore failed once on wake-up turn"), O.PlayerMoveFailures, 1);
	});

	return true;
}

#endif

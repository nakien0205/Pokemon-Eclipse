#if WITH_DEV_AUTOMATION_TESTS

// Batch 29 MoveBehavior rows, Gen VII rules: Nightmare and Yawn.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorNightmareYawnPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Nightmare = TEXT("Move.Nightmare");
	const TCHAR* const Yawn = TEXT("Move.Yawn");
	const TCHAR* const Curse = TEXT("Move.Curse");
	const TCHAR* const WakeUpSlap = TEXT("Move.WakeUpSlap");
	const TCHAR* const ElectricTerrain = TEXT("Move.ElectricTerrain");
	const TCHAR* const MistyTerrain = TEXT("Move.MistyTerrain");
	const TCHAR* const Safeguard = TEXT("Move.Safeguard");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide GhostUser = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 100};
	inline const FSide NormalTarget = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	inline const FSide InsomniaTarget = {TEXT("Species.Hypno"), TEXT("Ability.Insomnia"), 50, 50};
	inline const FSide MoldBreakerUser = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};
	inline const FSide MagicGuardTarget = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorNightmareYawnTest,
	"PokemonSolarus.Battle.MoveBehavior.SleepAndCountdowns.NightmareAndYawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorNightmareYawnTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorNightmareYawnPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Nightmare fails on awake target.
	FScenario AwakeFail{TEXT("Nightmare fails on awake target"), Nightmare, Harden};
	AwakeFail.Player = GhostUser;
	AwakeFail.Opponent = NormalTarget;
	Check(*this, Fixture.Catalog, AwakeFail, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Nightmare failed"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("No Nightmare volatile"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetNightmareId()));
	});

	// Nightmare lands on sleeping Normal-type target and deals 1/4 max HP at EndTurn.
	FScenario AsleepHit{TEXT("Nightmare damages sleeping Normal target"), Nightmare, Harden};
	AsleepHit.Player = GhostUser;
	AsleepHit.Opponent = NormalTarget;
	AsleepHit.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
	AsleepHit.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, AsleepHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Nightmare active"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetNightmareId()))
			&& T.TestEqual(TEXT("Lost 1/4 max HP"), O.TargetHPLost, O.TargetMaxHP / 4);
	});

	// Nightmare is blocked by Substitute.
	FScenario SubBlocked{TEXT("Nightmare blocked by Substitute"), Nightmare, Substitute};
	SubBlocked.Player = GhostUser;
	SubBlocked.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Check(*this, Fixture.Catalog, SubBlocked, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Nightmare blocked"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetNightmareId()));
	});

	// Magic Guard blocks Nightmare residual damage.
	FScenario MagicGuard{TEXT("Magic Guard blocks Nightmare"), Nightmare, Harden};
	MagicGuard.Player = GhostUser;
	MagicGuard.Opponent = MagicGuardTarget;
	MagicGuard.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
	MagicGuard.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, MagicGuard, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Nightmare volatile stays"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetNightmareId()))
			&& T.TestEqual(TEXT("No HP lost"), O.TargetHPLost, 0);
	});

	// Wake-Up Slap waking the target immediately removes Nightmare.
	FScenario WokenClears{TEXT("Waking clears Nightmare"), Nightmare, Harden};
	WokenClears.Player = GhostUser;
	WokenClears.PlayerTurnMoves = {Nightmare, WakeUpSlap};
	WokenClears.Opponent = NormalTarget;
	WokenClears.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
	WokenClears.Turns = 2;
	WokenClears.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, WokenClears, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Target awake"), O.TargetMajorStatus.IsValid())
			&& T.TestFalse(TEXT("Nightmare removed on wake"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetNightmareId()));
	});

	// Nightmare + Curse: both deal 1/4 max HP at EndTurn (orders 11 and 12).
	FScenario BothResidual{TEXT("Nightmare and Curse both tick"), Nightmare, Harden};
	BothResidual.Player = GhostUser;
	BothResidual.PlayerTurnMoves = {Nightmare, Curse};
	BothResidual.Opponent = NormalTarget;
	BothResidual.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
	BothResidual.Turns = 2;
	BothResidual.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, BothResidual, [](FAutomationTestBase& T, const FOutcome& O)
	{
		// Turn 1 EndTurn: 1 Nightmare tick; Turn 2 EndTurn: 1 Nightmare + 1 Curse tick = 3 quarters.
		return T.TestEqual(TEXT("Three quarter ticks total"), O.TargetHPLost, 3 * (O.TargetMaxHP / 4));
	});

	// Yawn: not asleep after turn 1 EndTurn, asleep after turn 2 EndTurn.
	FScenario YawnTurn1{TEXT("Yawn keeps target awake after turn 1"), Yawn, Harden};
	YawnTurn1.Player = NormalTarget;
	YawnTurn1.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	YawnTurn1.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, YawnTurn1, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Yawn active"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()))
			&& T.TestFalse(TEXT("Not asleep yet"), O.TargetMajorStatus.IsValid());
	});

	FScenario YawnTurn2{TEXT("Yawn puts target to sleep after turn 2"), Yawn, Harden};
	YawnTurn2.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnTurn2.PlayerTurnMoves = {Yawn, Harden};
	YawnTurn2.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	YawnTurn2.Turns = 2;
	YawnTurn2.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, YawnTurn2, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Yawn cleared"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()))
			&& T.TestEqual(TEXT("Target asleep"), O.TargetMajorStatus, FBattleMajorStatusRules::GetSleepId());
	});

	// Yawn fails when target already has a major status.
	FScenario YawnStatusFail{TEXT("Yawn fails on burned target"), Yawn, Harden};
	YawnStatusFail.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnStatusFail.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	YawnStatusFail.OpponentStatus = FBattleMajorStatusRules::GetBurnId();
	Check(*this, Fixture.Catalog, YawnStatusFail, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Yawn failed"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("No Yawn volatile"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()));
	});

	// Yawn blocked by Protect.
	FScenario YawnProtect{TEXT("Yawn blocked by Protect"), Yawn, Protect};
	YawnProtect.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnProtect.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, YawnProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("No Yawn volatile"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()));
	});

	// Yawn blocked by Insomnia at use time.
	FScenario YawnInsomnia{TEXT("Yawn blocked by Insomnia"), Yawn, Harden};
	YawnInsomnia.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnInsomnia.Opponent = InsomniaTarget;
	Check(*this, Fixture.Catalog, YawnInsomnia, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("No Yawn volatile"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()))
			&& T.TestEqual(TEXT("Insomnia activated"), O.Abilities.CountActivations(OpponentBattler, TEXT("Ability.Insomnia")), 1);
	});

	// Mold Breaker lands Yawn through Insomnia, then Insomnia blocks Sleep at EndTurn of turn 2.
	FScenario YawnMoldBreaker{TEXT("Mold Breaker Yawn still blocked by Insomnia at EndTurn"), Yawn, Harden};
	YawnMoldBreaker.Player = MoldBreakerUser;
	YawnMoldBreaker.PlayerTurnMoves = {Yawn, Harden};
	YawnMoldBreaker.Opponent = InsomniaTarget;
	YawnMoldBreaker.Turns = 2;
	YawnMoldBreaker.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, YawnMoldBreaker, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Yawn expired"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()))
			&& T.TestFalse(TEXT("Target still awake"), O.TargetMajorStatus.IsValid());
	});

	// Lum Berry immediately cures sleep inflicted by Yawn.
	FScenario YawnLum{TEXT("Lum Berry cures Yawn sleep immediately"), Yawn, Harden};
	YawnLum.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnLum.PlayerTurnMoves = {Yawn, Harden};
	YawnLum.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50, INDEX_NONE, TEXT("Item.LumBerry")};
	YawnLum.Turns = 2;
	YawnLum.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, YawnLum, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Target cured awake"), O.TargetMajorStatus.IsValid())
			&& T.TestFalse(TEXT("Lum Berry consumed"), O.bTargetHoldsItem);
	});

	// Electric Terrain and Safeguard block Yawn when it is used.
	FScenario YawnTerrain{TEXT("Electric Terrain blocks Yawn"), Yawn, ElectricTerrain};
	YawnTerrain.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnTerrain.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, YawnTerrain, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("No Yawn on Electric Terrain"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()));
	});

	FScenario YawnSafeguard{TEXT("Safeguard blocks Yawn"), Yawn, Safeguard};
	YawnSafeguard.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnSafeguard.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, YawnSafeguard, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("No Yawn through Safeguard"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()));
	});

	// Misty Terrain lets Yawn land and only stops the sleep.
	FScenario YawnMisty{TEXT("Yawn lands on Misty Terrain"), Yawn, MistyTerrain};
	YawnMisty.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnMisty.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Check(*this, Fixture.Catalog, YawnMisty, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Target drowsy"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()));
	});

	FScenario YawnMistySleep{TEXT("Misty Terrain stops the sleep Yawn brings"), Yawn, MistyTerrain};
	YawnMistySleep.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnMistySleep.PlayerTurnMoves = {Yawn, Harden};
	YawnMistySleep.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	YawnMistySleep.OpponentTurnMoves = {MistyTerrain, Harden};
	YawnMistySleep.Turns = 2;
	YawnMistySleep.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, YawnMistySleep, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Yawn expired"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()))
			&& T.TestFalse(TEXT("Target still awake"), O.TargetMajorStatus.IsValid());
	});

	// A Safeguard raised after Yawn landed does not save the drowsy target.
	FScenario LateSafeguard{TEXT("Late Safeguard does not stop the sleep"), Yawn, Safeguard};
	LateSafeguard.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	LateSafeguard.PlayerTurnMoves = {Yawn, Harden};
	LateSafeguard.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	LateSafeguard.OpponentTurnMoves = {Safeguard, Harden};
	LateSafeguard.Turns = 2;
	LateSafeguard.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, LateSafeguard, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Target asleep"), O.TargetMajorStatus, FBattleMajorStatusRules::GetSleepId());
	});

	// Switching out clears Yawn.
	FScenario YawnSwitch{TEXT("Switching clears Yawn"), Yawn, Harden};
	YawnSwitch.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	YawnSwitch.PlayerTurnMoves = {Yawn, Harden};
	YawnSwitch.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	YawnSwitch.bOpponentReserve = true;
	YawnSwitch.OpponentSwitchTurn = 1;
	YawnSwitch.Turns = 2;
	YawnSwitch.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, YawnSwitch, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Reserve awake"), O.TargetMajorStatus.IsValid())
			&& T.TestFalse(TEXT("Reserve has no Yawn"), O.TargetVolatiles.Contains(FBattleVolatileRules::GetYawnId()));
	});

	return true;
}

#endif

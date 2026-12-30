#if WITH_DEV_AUTOMATION_TESTS

// Batch 28 MoveBehavior rows, Gen VII rules: Rage, Destiny Bond, and Grudge.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleGuardsAndStates.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorRageDestinyGrudgePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Rage = TEXT("Move.Rage");
	const TCHAR* const DestinyBond = TEXT("Move.DestinyBond");
	const TCHAR* const Grudge = TEXT("Move.Grudge");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const PinMissile = TEXT("Move.PinMissile");
	const TCHAR* const Earthquake = TEXT("Move.Earthquake");
	const TCHAR* const CloseCombat = TEXT("Move.CloseCombat");
	const TCHAR* const Sandstorm = TEXT("Move.Sandstorm");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const RockSlide = TEXT("Move.RockSlide");
	const TCHAR* const ThunderWave = TEXT("Move.ThunderWave");

	inline const FSide FastUser = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 200};
	inline const FSide FastNormal = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	inline const FSide SlowOpponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRageTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.Rage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRageTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRageDestinyGrudgePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Single damaging hit raises Attack +1.
	FScenario SingleHit{TEXT("Rage raises Attack on damaging hit"), Rage, Tackle};
	SingleHit.Player = FastNormal;
	SingleHit.Opponent = SlowOpponent;
	Check(*this, Fixture.Catalog, SingleHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Rage volatile active"), O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetRageId()))
			&& T.TestEqual(TEXT("Attack rose by +1"), Stage(O.PlayerStages, EBattleStat::Attack), 1);
	});

	// Multi-hit raises Attack once per hit (3 hits -> +3).
	FScenario MultiHit{TEXT("Rage raises Attack per multi-hit"), Rage, PinMissile};
	MultiHit.Player = FastNormal;
	MultiHit.Opponent = {TEXT("Species.Beedrill"), TEXT("Ability.Swarm"), 50, 50};
	MultiHit.Dice.MultiHit = 7; // 3 hits
	Check(*this, Fixture.Catalog, MultiHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Attack rose by +3 from 3 hits"), Stage(O.PlayerStages, EBattleStat::Attack), 3);
	});

	// Caps at +6.
	FScenario Cap{TEXT("Rage caps Attack at +6"), Rage, Tackle};
	Cap.Player = FastNormal;
	Cap.PlayerStartStages = {{EBattleStat::Attack, 6}};
	Cap.Opponent = SlowOpponent;
	Check(*this, Fixture.Catalog, Cap, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Attack stays capped at +6"), Stage(O.PlayerStages, EBattleStat::Attack), 6);
	});

	// Cleared before next move (Tackle after Rage means Tackle hit does not trigger Rage).
	FScenario ClearedNextMove{TEXT("Rage clears when user acts next turn"), Rage, Tackle};
	ClearedNextMove.Player = FastNormal;
	ClearedNextMove.PlayerTurnMoves = {Rage, Tackle};
	ClearedNextMove.Opponent = SlowOpponent;
	ClearedNextMove.OpponentTurnMoves = {Harden, Tackle};
	ClearedNextMove.Turns = 2;
	Check(*this, Fixture.Catalog, ClearedNextMove, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Rage volatile cleared"), O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetRageId()))
			&& T.TestEqual(TEXT("Attack did not rise on turn 2"), Stage(O.PlayerStages, EBattleStat::Attack), 0);
	});

	// Status move does not trigger Rage.
	FScenario StatusNoBoost{TEXT("Status move does not trigger Rage"), Rage, Harden};
	StatusNoBoost.Player = FastNormal;
	StatusNoBoost.Opponent = SlowOpponent;
	Check(*this, Fixture.Catalog, StatusNoBoost, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Attack unchanged after Harden"), Stage(O.PlayerStages, EBattleStat::Attack), 0);
	});

	// Missed Rage does not apply Rage volatile.
	FScenario Miss{TEXT("Missed Rage does not activate"), Rage, Tackle};
	Miss.Player = FastNormal;
	Miss.Opponent = SlowOpponent;
	Miss.OpponentStartStages = {{EBattleStat::Evasion, 1}};
	Miss.Dice.Accuracy = 99;
	Check(*this, Fixture.Catalog, Miss, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Rage missed"), O.bMissed)
			&& T.TestFalse(TEXT("Rage volatile absent"), O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetRageId()))
			&& T.TestEqual(TEXT("Attack unchanged"), Stage(O.PlayerStages, EBattleStat::Attack), 0);
	});

	// Protected Rage does not activate.
	FScenario Protected{TEXT("Protected Rage does not activate"), Rage, Protect};
	Protected.Player = FastNormal;
	Protected.Opponent = SlowOpponent;
	Check(*this, Fixture.Catalog, Protected, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Rage volatile absent"), O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetRageId()));
	});

	// Substitute absorbs hit -> no Rage boost.
	FScenario BehindSub{TEXT("Rage does not boost when Substitute takes hit"), Rage, Tackle};
	BehindSub.Player = FastNormal;
	BehindSub.PlayerTurnMoves = {Substitute, Rage};
	BehindSub.Opponent = SlowOpponent;
	BehindSub.OpponentTurnMoves = {Harden, Tackle};
	BehindSub.Turns = 2;
	Check(*this, Fixture.Catalog, BehindSub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Rage volatile active"), O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetRageId()))
			&& T.TestEqual(TEXT("Attack unchanged behind Substitute"), Stage(O.PlayerStages, EBattleStat::Attack), 0);
	});

	// Paralyzed next turn still clears Rage in PreMove.
	FScenario ParalyzedClear{TEXT("Rage clears even when paralyzed next turn"), Rage, Harden};
	ParalyzedClear.Player = FastNormal;
	ParalyzedClear.PlayerStatus = FBattleMajorStatusRules::GetParalysisId();
	ParalyzedClear.PlayerTurnMoves = {Rage, Tackle};
	ParalyzedClear.Opponent = SlowOpponent;
	ParalyzedClear.OpponentTurnMoves = {Harden, Tackle};
	ParalyzedClear.Dice.OtherDraws = {{TEXT("Condition.Paralysis"), 0}};
	ParalyzedClear.Turns = 2;
	Check(*this, Fixture.Catalog, ParalyzedClear, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Rage volatile cleared on turn 2"), O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetRageId()));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDestinyBondTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.DestinyBond",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDestinyBondTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRageDestinyGrudgePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Same-turn KO takes opponent down too; last-Pokemon simultaneous KO is Defeat.
	FScenario SameTurnKO{TEXT("Destiny Bond KOs attacker on same turn"), DestinyBond, Earthquake};
	SameTurnKO.Player = FastUser;
	SameTurnKO.PlayerHPDivisor = 10;
	SameTurnKO.Opponent = {TEXT("Species.Rhydon"), TEXT("Ability.RockHead"), 50, 50};
	SameTurnKO.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, SameTurnKO, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted"), O.PlayerHPAfter, 0)
			&& T.TestEqual(TEXT("Opponent fainted from Destiny Bond"), O.TargetHPAfter, 0)
			&& T.TestEqual(TEXT("Simultaneous faint is Defeat"), O.BattleOutcome, EBattleOutcome::Defeat)
			&& T.TestEqual(TEXT("Cause is SimultaneousFaint"), O.OutcomeCause, EBattleOutcomeCause::SimultaneousFaint);
	});

	// Persists into next turn if attacker acts before Destiny Bond user moves again.
	FScenario NextTurnKO{TEXT("Destiny Bond persists until user next move"), DestinyBond, Harden};
	NextTurnKO.Player = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 100};
	NextTurnKO.PlayerHPDivisor = 10;
	NextTurnKO.PlayerTurnMoves = {DestinyBond, Tackle};
	NextTurnKO.Opponent = {TEXT("Species.Rhydon"), TEXT("Ability.RockHead"), 50, 200};
	NextTurnKO.OpponentTurnMoves = {Harden, Earthquake};
	NextTurnKO.bPlayerReserve = true;
	NextTurnKO.bOpponentReserve = true;
	NextTurnKO.Turns = 2;
	Check(*this, Fixture.Catalog, NextTurnKO, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted on turn 2"), O.PlayerHPAfter, 0)
			&& T.TestEqual(TEXT("Opponent fainted from Destiny Bond on turn 2"), O.TargetHPAfter, 0);
	});

	// Bypasses Magic Guard and Focus Sash.
	FScenario BypassMagicGuard{TEXT("Destiny Bond bypasses Magic Guard and Focus Sash"), DestinyBond, Earthquake};
	BypassMagicGuard.Player = FastUser;
	BypassMagicGuard.PlayerHPDivisor = 10;
	BypassMagicGuard.Opponent = {TEXT("Species.Alakazam"), TEXT("Ability.MagicGuard"), 50, 50, INDEX_NONE, TEXT("Item.FocusSash")};
	BypassMagicGuard.Opponent.Level = 100;
	BypassMagicGuard.bPlayerReserve = true;
	BypassMagicGuard.bOpponentReserve = true;
	Check(*this, Fixture.Catalog, BypassMagicGuard, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted"), O.PlayerHPAfter, 0)
			&& T.TestEqual(TEXT("Magic Guard + Focus Sash attacker still fainted"), O.TargetHPAfter, 0);
	});

	// A spread move still hits every target before Destiny Bond takes the attacker down.
	FSpreadScenario SpreadKO{TEXT("Destiny Bond waits for the rest of a spread move"), RockSlide};
	SpreadKO.User = {TEXT("Species.Rhydon"), TEXT("Ability.RockHead"), 50, 50};
	SpreadKO.Others = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 5, 40};
	SpreadKO.OpponentRight = FSide{TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 40};
	SpreadKO.Actions = {{OpponentBattler, DestinyBond, 200, EBattlePosition::Left}};
	SpreadKO.bReserves = true;
	CheckSpread(*this, Fixture.Catalog, SpreadKO, [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		return T.TestEqual(TEXT("Destiny Bond holder fainted"), O.OpponentLeft.HPLost, O.OpponentLeft.MaxHP)
			&& T.TestTrue(TEXT("Second target still took Rock Slide"), O.OpponentRight.HPLost > 0)
			&& T.TestEqual(TEXT("Attacker fainted from Destiny Bond"), O.UserHPAfter, 0);
	});

	// Does NOT trigger on residual damage (burn).
	FScenario ResidualNoTrigger{TEXT("Destiny Bond does not trigger on burn KO"), DestinyBond, Harden};
	ResidualNoTrigger.Player = FastUser;
	ResidualNoTrigger.Player.Level = 5;
	ResidualNoTrigger.PlayerHPDivisor = 20;
	ResidualNoTrigger.PlayerStatus = FBattleMajorStatusRules::GetBurnId();
	ResidualNoTrigger.Opponent = SlowOpponent;
	ResidualNoTrigger.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, ResidualNoTrigger, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted from burn"), O.PlayerHPAfter, 0)
			&& T.TestTrue(TEXT("Opponent survived burn KO"), O.TargetHPAfter > 0);
	});

	// Cleared when user uses another move.
	FScenario ClearedAfterOtherMove{TEXT("Destiny Bond clears on next move"), DestinyBond, Harden};
	ClearedAfterOtherMove.Player = FastUser;
	ClearedAfterOtherMove.PlayerHPDivisor = 10;
	ClearedAfterOtherMove.PlayerTurnMoves = {DestinyBond, Tackle};
	ClearedAfterOtherMove.Opponent = {TEXT("Species.Rhydon"), TEXT("Ability.RockHead"), 50, 50};
	ClearedAfterOtherMove.OpponentTurnMoves = {Harden, Earthquake};
	ClearedAfterOtherMove.Turns = 2;
	Check(*this, Fixture.Catalog, ClearedAfterOtherMove, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted on turn 2"), O.PlayerHPAfter, 0)
			&& T.TestTrue(TEXT("Opponent survived because Destiny Bond cleared"), O.TargetHPAfter > 0);
	});

	// Consecutive Destiny Bond fails AND clears volatile, so turn 3 succeeds.
	FScenario Consecutive{TEXT("Consecutive Destiny Bond fails then succeeds turn 3"), DestinyBond, Harden};
	Consecutive.Player = FastUser;
	Consecutive.Opponent = SlowOpponent;
	Consecutive.Turns = 2;
	Check(*this, Fixture.Catalog, Consecutive, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Second Destiny Bond failed"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Destiny Bond cleared after consecutive fail"),
				O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetDestinyBondId()));
	});

	FScenario ThirdTurn{TEXT("Destiny Bond succeeds again on turn 3"), DestinyBond, Harden};
	ThirdTurn.Player = FastUser;
	ThirdTurn.Opponent = SlowOpponent;
	ThirdTurn.Turns = 3;
	Check(*this, Fixture.Catalog, ThirdTurn, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Only turn 2 failed"), O.PlayerMoveFailures, 1)
			&& T.TestTrue(TEXT("Destiny Bond active again on turn 3"),
				O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetDestinyBondId()));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorGrudgeTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.Grudge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorGrudgeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRageDestinyGrudgePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Same-turn KO depletes knocking-out move's PP to 0.
	FScenario SameTurnKO{TEXT("Grudge empties attacker move PP on KO"), Grudge, Earthquake};
	SameTurnKO.Player = FastUser;
	SameTurnKO.PlayerHPDivisor = 10;
	SameTurnKO.Opponent = {TEXT("Species.Rhydon"), TEXT("Ability.RockHead"), 50, 50};
	SameTurnKO.bPlayerReserve = true;
	Check(*this, Fixture.Catalog, SameTurnKO, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted"), O.PlayerHPAfter, 0)
			&& T.TestTrue(TEXT("Opponent survived"), O.TargetHPAfter > 0)
			&& T.TestEqual(TEXT("Earthquake PP depleted to 0"), O.OpponentMoveRemainingPP, 0);
	});

	// Residual KO does NOT trigger Grudge.
	FScenario ResidualNoTrigger{TEXT("Grudge does not trigger on burn KO"), Grudge, Harden};
	ResidualNoTrigger.Player = FastUser;
	ResidualNoTrigger.Player.Level = 5;
	ResidualNoTrigger.PlayerHPDivisor = 20;
	ResidualNoTrigger.PlayerStatus = FBattleMajorStatusRules::GetBurnId();
	ResidualNoTrigger.Opponent = SlowOpponent;
	ResidualNoTrigger.bResolveLastEndTurn = true;
	Check(*this, Fixture.Catalog, ResidualNoTrigger, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Player fainted from burn"), O.PlayerHPAfter, 0)
			&& T.TestTrue(TEXT("Harden PP unaffected"), O.OpponentMoveRemainingPP > 0);
	});

	// Cleared in PreMove before next action.
	FScenario ClearedNextTurn{TEXT("Grudge clears on user next pre-move"), Grudge, Harden};
	ClearedNextTurn.Player = FastUser;
	ClearedNextTurn.PlayerHPDivisor = 10;
	ClearedNextTurn.PlayerTurnMoves = {Grudge, Tackle};
	ClearedNextTurn.Opponent = {TEXT("Species.Rhydon"), TEXT("Ability.RockHead"), 50, 50};
	ClearedNextTurn.OpponentTurnMoves = {Harden, Earthquake};
	ClearedNextTurn.Turns = 2;
	Check(*this, Fixture.Catalog, ClearedNextTurn, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Grudge volatile cleared"),
			O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetGrudgeId()));
	});

	// Consecutive Grudge succeeds (PreMove clears it first).
	FScenario Consecutive{TEXT("Consecutive Grudge succeeds"), Grudge, Harden};
	Consecutive.Player = FastUser;
	Consecutive.Opponent = SlowOpponent;
	Consecutive.Turns = 2;
	Check(*this, Fixture.Catalog, Consecutive, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Neither Grudge failed"), O.PlayerMoveFailures, 0)
			&& T.TestTrue(TEXT("Grudge remains active"),
				O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetGrudgeId()));
	});
	return true;
}

#endif

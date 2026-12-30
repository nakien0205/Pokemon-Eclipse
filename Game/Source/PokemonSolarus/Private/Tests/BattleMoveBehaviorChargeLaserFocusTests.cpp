#if WITH_DEV_AUTOMATION_TESTS

// Batch 28 MoveBehavior rows, Gen VII rules: Charge and Laser Focus.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleGuardsAndStates.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorChargeLaserFocusPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Charge = TEXT("Move.Charge");
	const TCHAR* const LaserFocus = TEXT("Move.LaserFocus");
	const TCHAR* const Thunderbolt = TEXT("Move.Thunderbolt");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const PsychUp = TEXT("Move.PsychUp");
	const TCHAR* const Transform = TEXT("Move.Transform");
	const TCHAR* const LuckyChant = TEXT("Move.LuckyChant");
	const TCHAR* const Protect = TEXT("Move.Protect");

	inline const FSide ElectricUser = {TEXT("Species.Raichu"), TEXT("Ability.Static"), 50, 200};
	inline const FSide NormalOpponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorChargeTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.Charge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorChargeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorChargeLaserFocusPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Raises Sp. Def +1 and sets Charge volatile.
	FScenario Setup{TEXT("Charge raises SpDef and activates"), Charge, Harden};
	Setup.Player = ElectricUser;
	Setup.Opponent = NormalOpponent;
	Check(*this, Fixture.Catalog, Setup, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("SpDef rose by +1"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 1)
			&& T.TestTrue(TEXT("Charge volatile active"), O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetChargeId()));
	});

	// Doubles next Electric move power and consumes Charge.
	FOutcome PlainOutcome;
	FOutcome ChargedOutcome;
	FString Error;
	FScenario Plain{TEXT("Plain Thunderbolt"), Thunderbolt, Tackle};
	Plain.Player = ElectricUser;
	Plain.Opponent = NormalOpponent;
	Plain.Dice.DamageRoll = 0;

	FScenario Charged{TEXT("Charged Thunderbolt"), Thunderbolt, Harden};
	Charged.Player = ElectricUser;
	Charged.PlayerTurnMoves = {Charge, Thunderbolt};
	Charged.Opponent = NormalOpponent;
	Charged.OpponentTurnMoves = {Harden, Tackle};
	Charged.Dice.DamageRoll = 0;
	Charged.Turns = 2;

	if (!TryRun(Fixture.Catalog, Plain, PlainOutcome, Error)
		|| !TryRun(Fixture.Catalog, Charged, ChargedOutcome, Error))
	{
		AddError(Error);
		return false;
	}
	TestTrue(TEXT("Charged Thunderbolt deals at least 1.85x plain damage"),
		ChargedOutcome.LastUseDamage * 100 >= PlainOutcome.TargetDamageDealt * 185);
	TestFalse(TEXT("Charge consumed after Thunderbolt"),
		ChargedOutcome.PlayerVolatiles.Contains(BattleGuardsAndStates::GetChargeId()));

	// Gen VII: non-Electric move also consumes Charge.
	FScenario NonElectric{TEXT("Non-Electric move consumes Charge"), Charge, Harden};
	NonElectric.Player = ElectricUser;
	NonElectric.PlayerTurnMoves = {Charge, Tackle};
	NonElectric.Opponent = NormalOpponent;
	NonElectric.Turns = 2;
	Check(*this, Fixture.Catalog, NonElectric, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Charge consumed after Tackle"),
			O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetChargeId()));
	});

	// Consecutive Charge succeeds and keeps Charge active.
	FScenario RepeatCharge{TEXT("Consecutive Charge refreshes"), Charge, Harden};
	RepeatCharge.Player = ElectricUser;
	RepeatCharge.PlayerStartStages = {{EBattleStat::SpecialDefense, 6}};
	RepeatCharge.Opponent = NormalOpponent;
	RepeatCharge.Turns = 2;
	Check(*this, Fixture.Catalog, RepeatCharge, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Charge did not fail even at +6 SpDef"), O.PlayerMoveFailures, 0)
			&& T.TestTrue(TEXT("Charge remains active"),
				O.PlayerVolatiles.Contains(BattleGuardsAndStates::GetChargeId()));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorLaserFocusTest,
	"PokemonSolarus.Battle.MoveBehavior.GuardsAndStates.LaserFocus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorLaserFocusTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorChargeLaserFocusPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Guarantees crit on turn 2 even with Critical = Maximum.
	FScenario NextTurnCrit{TEXT("Laser Focus guarantees crit turn 2"), Tackle, Harden};
	NextTurnCrit.Player = ElectricUser;
	NextTurnCrit.PlayerTurnMoves = {LaserFocus, Tackle};
	NextTurnCrit.Opponent = NormalOpponent;
	NextTurnCrit.Dice.Critical = Maximum;
	NextTurnCrit.Turns = 2;
	Check(*this, Fixture.Catalog, NextTurnCrit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Turn 2 attack was a critical hit"), O.bCritical);
	});

	// Expires at end of turn 2 so turn 3 does not crit.
	FScenario Expires{TEXT("Laser Focus expires after turn 2"), Tackle, Harden};
	Expires.Player = ElectricUser;
	Expires.PlayerTurnMoves = {LaserFocus, Harden, Tackle};
	Expires.Opponent = NormalOpponent;
	Expires.Dice.Critical = Maximum;
	Expires.Turns = 3;
	Check(*this, Fixture.Catalog, Expires, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Laser Focus expired after turn 2"),
				O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLaserFocusId()))
			&& T.TestFalse(TEXT("Turn 3 attack was not critical"), O.bCritical);
	});

	// Reuse on turn 2 refreshes duration so turn 3 crits.
	FScenario Refresh{TEXT("Laser Focus refresh extends duration"), Tackle, Harden};
	Refresh.Player = ElectricUser;
	Refresh.PlayerTurnMoves = {LaserFocus, LaserFocus, Tackle};
	Refresh.Opponent = NormalOpponent;
	Refresh.Dice.Critical = Maximum;
	Refresh.Turns = 3;
	Check(*this, Fixture.Catalog, Refresh, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No failure on turn 3 attack"), O.PlayerMoveFailures, 0)
			&& T.TestTrue(TEXT("Turn 3 attack crit after refresh"), O.bCritical);
	});

	// Blocked by Battle Armor and Lucky Chant.
	FScenario VsBattleArmor{TEXT("Battle Armor blocks Laser Focus crit"), Tackle, Harden};
	VsBattleArmor.Player = ElectricUser;
	VsBattleArmor.PlayerTurnMoves = {LaserFocus, Tackle};
	VsBattleArmor.Opponent = {TEXT("Species.Kabutops"), TEXT("Ability.BattleArmor"), 50, 50};
	VsBattleArmor.Dice.Critical = Maximum;
	VsBattleArmor.Turns = 2;
	Check(*this, Fixture.Catalog, VsBattleArmor, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Battle Armor blocked Laser Focus crit"), O.bCritical);
	});

	FScenario VsLuckyChant{TEXT("Lucky Chant blocks Laser Focus crit"), Tackle, LuckyChant};
	VsLuckyChant.Player = ElectricUser;
	VsLuckyChant.PlayerTurnMoves = {LaserFocus, Tackle};
	VsLuckyChant.Opponent = NormalOpponent;
	VsLuckyChant.OpponentTurnMoves = {LuckyChant, Harden};
	VsLuckyChant.Dice.Critical = Maximum;
	VsLuckyChant.Turns = 2;
	Check(*this, Fixture.Catalog, VsLuckyChant, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Lucky Chant blocked Laser Focus crit"), O.bCritical);
	});

	// Copied by Psych Up and Transform.
	FScenario PsychUpCopy{TEXT("Psych Up copies Laser Focus"), PsychUp, LaserFocus};
	PsychUpCopy.Player = {TEXT("Species.Alakazam"), TEXT("Ability.Synchronize"), 50, 50};
	PsychUpCopy.Opponent = {TEXT("Species.Mewtwo"), TEXT("Ability.Pressure"), 50, 200};
	Check(*this, Fixture.Catalog, PsychUpCopy, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Psych Up copied Laser Focus"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLaserFocusId()));
	});

	FScenario TransformCopy{TEXT("Transform copies Laser Focus"), Transform, LaserFocus};
	TransformCopy.Player = {TEXT("Species.Ditto"), TEXT("Ability.Limber"), 50, 50};
	TransformCopy.Opponent = {TEXT("Species.Mewtwo"), TEXT("Ability.Pressure"), 50, 200};
	Check(*this, Fixture.Catalog, TransformCopy, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Transform copied Laser Focus"),
			O.PlayerVolatiles.Contains(FBattleVolatileRules::GetLaserFocusId()));
	});
	return true;
}

#endif

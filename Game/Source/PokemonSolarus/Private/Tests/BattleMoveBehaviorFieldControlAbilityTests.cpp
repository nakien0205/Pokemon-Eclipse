#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 6 MoveBehavior rows: abilities that control weather, leaving, or PP, Gen VII
// rules. Drought sets sun on entry, Cloud Nine suppresses every weather effect, Magnet Pull
// holds Steel types, Pressure makes opposing moves cost more PP.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorFieldControlAbilityPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	inline const FSide Drought = {TEXT("Species.Ninetales"), TEXT("Ability.Drought"), 50, 100};
	inline const FSide CloudNine = {TEXT("Species.Golduck"), TEXT("Ability.CloudNine"), 50, 50};
	inline const FSide PlainGolduck = {TEXT("Species.Golduck"), TEXT("Ability.Damp"), 50, 50};
	inline const FSide Pressure = {TEXT("Species.Mewtwo"), TEXT("Ability.Pressure"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDroughtTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Drought",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDroughtTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorFieldControlAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Solar Beam skips its charge turn only in effective harsh sunlight.
	const auto CheckHits = [this, &Catalog](const TCHAR* Label, const FSide& Player, const FSide& Opponent, const int32 Hits)
	{
		FScenario Scenario{Label, TEXT("Move.SolarBeam")};
		Scenario.Player = Player;
		Scenario.Opponent = Opponent;
		Check(*this, Catalog, Scenario, [Hits](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Hits on turn 1"), O.DamageEvents, Hits); });
	};
	const FSide PlainNinetales = {TEXT("Species.Ninetales"), TEXT("Ability.FlashFire"), 50, 100};
	const FSide SlowDrizzle = {TEXT("Species.Pelipper"), TEXT("Ability.Drizzle"), 50, 50};
	const FSide FastDrizzle = {TEXT("Species.Pelipper"), TEXT("Ability.Drizzle"), 50, 150};
	CheckHits(TEXT("Solar Beam under Drought"), Drought, Bulky, 1);
	CheckHits(TEXT("Solar Beam without sun"), PlainNinetales, Bulky, 0);
	CheckHits(TEXT("A slower Drizzle replaces the sun"), Drought, SlowDrizzle, 0);
	CheckHits(TEXT("A slower Drought replaces the rain"), Drought, FastDrizzle, 1);
	CheckHits(TEXT("Cloud Nine suppresses the sun"), Drought, CloudNine, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorCloudNineTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.CloudNine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorCloudNineTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorFieldControlAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Chip{TEXT("Sandstorm against Cloud Nine"), TEXT("Move.Sandstorm")};
	Chip.Opponent = CloudNine;
	Chip.bResolveLastEndTurn = true;
	Check(*this, Catalog, Chip, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The holder takes no sandstorm damage"), O.TargetHPLost, 0)
				&& T.TestEqual(TEXT("Nor does the other side"), O.PlayerHPAfter, O.PlayerHPBefore);
		});
	FScenario PlainChip = Chip;
	PlainChip.Label = TEXT("Sandstorm against Damp");
	PlainChip.Opponent = PlainGolduck;
	Check(*this, Catalog, PlainChip, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("The sandstorm deals 1/16"), O.TargetHPLost, O.TargetMaxHP / 16); });

	// Turn 1 sets the sandstorm, turn 2 forces the holder out: only turn 2's end deals damage.
	FScenario Leaves = Chip;
	Leaves.Label = TEXT("The sandstorm resumes once Cloud Nine leaves");
	Leaves.PlayerFirstTurnMove = TEXT("Move.Sandstorm");
	Leaves.Move = TEXT("Move.Roar");
	Leaves.bOpponentReserve = true;
	Leaves.Turns = 2;
	Check(*this, Catalog, Leaves, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The player takes one sandstorm hit"),
				O.PlayerHPBefore - O.PlayerHPAfter, O.PlayerMaxHP / 16);
		});

	const auto CheckSwiftSwim = [this, &Catalog](const TCHAR* Label, const FSide& Opponent, const bool bFirst)
	{
		FScenario Scenario{Label, TEXT("Move.Tackle")};
		Scenario.PlayerFirstTurnMove = TEXT("Move.RainDance");
		Scenario.Player = {TEXT("Species.Kabutops"), TEXT("Ability.SwiftSwim"), 50, 40};
		Scenario.Opponent = Opponent;
		Scenario.Turns = 2;
		Check(*this, Catalog, Scenario, [bFirst](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Swift Swim moves first"), O.bPlayerMovedFirstLastTurn, bFirst); });
	};
	CheckSwiftSwim(TEXT("Swift Swim in rain"), PlainGolduck, true);
	CheckSwiftSwim(TEXT("Swift Swim in suppressed rain"), CloudNine, false);

	// Rain boosts Water moves by half; Cloud Nine removes the boost. Both targets are Golduck.
	int32 Damage[2] = {0, 0};
	const FSide Targets[2] = {PlainGolduck, CloudNine};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FScenario HydroPump{TEXT("Hydro Pump in rain"), TEXT("Move.HydroPump")};
		HydroPump.PlayerFirstTurnMove = TEXT("Move.RainDance");
		HydroPump.Opponent = Targets[Index];
		HydroPump.Turns = 2;
		Check(*this, Catalog, HydroPump, [&Damage, Index](FAutomationTestBase&, const FOutcome& O)
			{ Damage[Index] = O.TargetHPLost; return true; });
	}
	TestTrue(TEXT("Cloud Nine removes the rain's damage boost"), Damage[1] > 0 && Damage[0] > Damage[1]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMagnetPullTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.MagnetPull",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMagnetPullTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorFieldControlAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckSwitch = [this, &Catalog](const TCHAR* Label, const TCHAR* Ability, const FSide& Opponent, const bool bCanSwitch)
	{
		FScenario Scenario{Label, TEXT("Move.Harden")};
		Scenario.Player = {TEXT("Species.Magneton"), Ability, 50, 100};
		Scenario.Opponent = Opponent;
		Scenario.bOpponentReserve = true;
		Scenario.bReadTargetSwitchLegality = true;
		Check(*this, Catalog, Scenario, [bCanSwitch](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("The target may switch"), O.bTargetCanSwitchNextTurn, bCanSwitch); });
	};
	const FSide Steel = {TEXT("Species.Excadrill"), TEXT("Ability.SandForce"), 50, 50};
	CheckSwitch(TEXT("Magnet Pull against a Steel type"), TEXT("Ability.MagnetPull"), Steel, false);
	CheckSwitch(TEXT("Magnet Pull against a Normal type"), TEXT("Ability.MagnetPull"), Bulky, true);
	CheckSwitch(TEXT("Sturdy against a Steel type"), TEXT("Ability.Sturdy"), Steel, true);

	const FAbilityId MagnetPull = FBattleAbilityRules::GetMagnetPullId();
	TestTrue(TEXT("An active holder traps an opposing Steel type"),
		FBattleAbilityRules::ShouldMagnetPullPreventExit(MagnetPull, false, true, true, true, false));
	TestFalse(TEXT("A Steel and Ghost type still leaves"),
		FBattleAbilityRules::ShouldMagnetPullPreventExit(MagnetPull, false, true, true, true, true));
	TestFalse(TEXT("A suppressed holder traps nothing"),
		FBattleAbilityRules::ShouldMagnetPullPreventExit(MagnetPull, true, true, true, true, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPressureTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Pressure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPressureTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorFieldControlAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckPP = [this, &Catalog](const TCHAR* Label, const TCHAR* Move, const int32 Turns, const int32 Expected)
	{
		FScenario Scenario{Label, Move};
		Scenario.Opponent = Pressure;
		Scenario.Turns = Turns;
		Check(*this, Catalog, Scenario, [Label, Expected](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(FString::Printf(TEXT("%s: PP spent"), Label), O.PlayerMovePPSpent, Expected); });
	};
	CheckPP(TEXT("A move aimed at the holder"), TEXT("Move.Tackle"), 1, 2);
	CheckPP(TEXT("A status move aimed at the holder"), TEXT("Move.ThunderWave"), 1, 2);
	CheckPP(TEXT("A self-targeted move"), TEXT("Move.Harden"), 1, 1);
	CheckPP(TEXT("A move on the user's side"), TEXT("Move.LightScreen"), 1, 1);
	CheckPP(TEXT("A weather move"), TEXT("Move.RainDance"), 1, 2);
	CheckPP(TEXT("Spikes"), TEXT("Move.Spikes"), 1, 2);
	CheckPP(TEXT("Stealth Rock"), TEXT("Move.StealthRock"), 1, 2);
	CheckPP(TEXT("Toxic Spikes"), TEXT("Move.ToxicSpikes"), 1, 2);
	CheckPP(TEXT("Sticky Web"), TEXT("Move.StickyWeb"), 1, 1);
	CheckPP(TEXT("A charge move pays once"), TEXT("Move.SolarBeam"), 2, 2);
	CheckPP(TEXT("A rampage pays once"), TEXT("Move.Outrage"), 2, 2);

	FScenario LastPP{TEXT("The last PP still pays for the move"), TEXT("Move.Tackle")};
	LastPP.Opponent = Pressure;
	LastPP.PlayerMoveStartPP = 1;
	Check(*this, Catalog, LastPP, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("PP stops at 0"), O.PlayerMovePPSpent, 1)
				&& T.TestTrue(TEXT("The move still hits"), O.TargetHPLost > 0);
		});

	// The ally holds Pressure too, but only the two opposing holders add PP.
	FSpreadScenario Spread{TEXT("Earthquake past three Pressure holders"), TEXT("Move.Earthquake")};
	Spread.Others = Pressure;
	CheckSpread(*this, Catalog, Spread, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{ return T.TestEqual(TEXT("PP spent"), O.UserMovePPSpent, 3); });
	return true;
}

#endif

#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for Belly Drum and Acupressure.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorBellyDrumTest,
	"PokemonSolarus.Battle.MoveBehavior.StageSetup.BellyDrum",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorBellyDrumTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	// Standard Belly Drum from -2 Atk raises to +6 with no spurious EffectCapped, cuts floor(MaxHP/2).
	FScenario FromNeg{TEXT("Belly Drum from -2 Atk"), TEXT("Move.BellyDrum")};
	FromNeg.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	FromNeg.PlayerStartStages = {{EBattleStat::Attack, -2}};
	Check(*this, Fixture.Catalog, FromNeg, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const int32 Cost = O.PlayerMaxHP / 2;
		return T.TestEqual(TEXT("Atk maximized"), Stage(O.PlayerStages, EBattleStat::Attack), 6)
			&& T.TestEqual(TEXT("HP cut by floor(MaxHP/2)"), O.PlayerHPAfter, O.PlayerMaxHP - Cost)
			&& T.TestFalse(TEXT("no spurious EffectCapped"), O.EventLog.Contains(TEXT("45 src=")));
	});

	// Bypasses Magic Guard.
	FScenario MagicGuard{TEXT("Belly Drum bypasses Magic Guard"), TEXT("Move.BellyDrum")};
	MagicGuard.Player = {TEXT("Species.Alakazam"), TEXT("Ability.MagicGuard"), 50, 200};
	Check(*this, Fixture.Catalog, MagicGuard, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Atk maximized"), Stage(O.PlayerStages, EBattleStat::Attack), 6)
			&& T.TestEqual(TEXT("HP still cut"), O.PlayerHPAfter, O.PlayerMaxHP - (O.PlayerMaxHP / 2));
	});

	// Triggers Sitrus Berry right after cutting HP on an even-MaxHP user (Blastoise Lv50: 154 HP).
	FScenario Sitrus{TEXT("Belly Drum triggers Sitrus Berry"), TEXT("Move.BellyDrum")};
	Sitrus.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200, INDEX_NONE, TEXT("Item.SitrusBerry")};
	Check(*this, Fixture.Catalog, Sitrus, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const int32 AfterCut = O.PlayerMaxHP - (O.PlayerMaxHP / 2);
		const int32 Expected = FMath::Min(O.PlayerMaxHP, AfterCut + FMath::Max(1, O.PlayerMaxHP / 4));
		return T.TestEqual(TEXT("Atk maximized"), Stage(O.PlayerStages, EBattleStat::Attack), 6)
			&& T.TestEqual(TEXT("even MaxHP leaves <= half"), AfterCut * 2 <= O.PlayerMaxHP, true)
			&& T.TestFalse(TEXT("Sitrus Berry consumed"), O.bPlayerHoldsItem)
			&& T.TestEqual(TEXT("HP healed by Sitrus"), O.PlayerHPAfter, Expected);
	});

	// On an odd-MaxHP user (Snorlax Lv50: 235 HP), cutting floor(235/2)=117 leaves 118 (>50%) so Sitrus waits.
	FScenario OddSitrus{TEXT("Belly Drum on odd MaxHP leaves Sitrus Berry"), TEXT("Move.BellyDrum")};
	OddSitrus.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200, INDEX_NONE, TEXT("Item.SitrusBerry")};
	Check(*this, Fixture.Catalog, OddSitrus, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Atk maximized"), Stage(O.PlayerStages, EBattleStat::Attack), 6)
			&& T.TestTrue(TEXT("odd MaxHP leaves > half"), O.PlayerHPAfter * 2 > O.PlayerMaxHP)
			&& T.TestTrue(TEXT("Sitrus Berry kept"), O.bPlayerHoldsItem);
	});

	// Fails when HP <= floor(MaxHP / 2).
	FScenario LowHP{TEXT("Belly Drum fails at half HP"), TEXT("Move.BellyDrum")};
	LowHP.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	LowHP.PlayerHPDivisor = 2;
	Check(*this, Fixture.Catalog, LowHP, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("HP unchanged"), O.PlayerHPAfter, O.PlayerHPBefore)
			&& T.TestEqual(TEXT("Atk unchanged"), Stage(O.PlayerStages, EBattleStat::Attack), 0);
	});

	// Fails when Atk is already +6.
	FScenario MaxAtk{TEXT("Belly Drum fails at +6 Atk"), TEXT("Move.BellyDrum")};
	MaxAtk.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	MaxAtk.PlayerStartStages = {{EBattleStat::Attack, 6}};
	Check(*this, Fixture.Catalog, MaxAtk, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("HP unchanged"), O.PlayerHPAfter, O.PlayerHPBefore);
	});

	// Does not trigger Assurance double power (no Damage event emitted by Belly Drum).
	FScenario Assurance{TEXT("Belly Drum emits no Damage event"), TEXT("Move.BellyDrum"), TEXT("Move.Assurance")};
	Assurance.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	Assurance.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Check(*this, Fixture.Catalog, Assurance, [](FAutomationTestBase& T, const FOutcome& O)
	{
		// Only one Damage event (Assurance itself), never one from Belly Drum.
		const int32 Cost = O.PlayerMaxHP / 2;
		return T.TestEqual(TEXT("Atk maximized"), Stage(O.PlayerStages, EBattleStat::Attack), 6)
			&& T.TestFalse(TEXT("no Belly Drum Damage event"),
				O.EventLog.Contains(TEXT("21 src=11/Move.BellyDrum")))
			&& T.TestTrue(TEXT("took HP cut"), O.PlayerHPAfter <= O.PlayerMaxHP - Cost);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAcupressureTest,
	"PokemonSolarus.Battle.MoveBehavior.StageSetup.Acupressure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAcupressureTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	// Deterministic draw 2 picks SpecialAttack (index 2) when all 7 stats are eligible.
	FScenario PickSpA{TEXT("Acupressure picks drawn stat"), TEXT("Move.Acupressure")};
	PickSpA.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	PickSpA.Dice.OtherDraws.Add({TEXT("Rule.Move.RandomStatStage"), 2u});
	Check(*this, Fixture.Catalog, PickSpA, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("SpA +2"), Stage(O.PlayerStages, EBattleStat::SpecialAttack), 2)
			&& T.TestEqual(TEXT("Atk 0"), Stage(O.PlayerStages, EBattleStat::Attack), 0);
	});

	// Skips maxed Attack (+6) and clamps +5 -> +6 with EffectCapped.
	FScenario Clamp{TEXT("Acupressure skips +6 and clamps +5"), TEXT("Move.Acupressure")};
	Clamp.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	Clamp.PlayerStartStages = {{EBattleStat::Attack, 6}, {EBattleStat::Defense, 5}};
	Clamp.Dice.OtherDraws.Add({TEXT("Rule.Move.RandomStatStage"), 0u});
	Check(*this, Fixture.Catalog, Clamp, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Def clamped to +6"), Stage(O.PlayerStages, EBattleStat::Defense), 6)
			// A delta of 0 would make the battle text add "won't go any higher!" after "rose!".
			&& T.TestTrue(TEXT("EffectCapped keeps the applied change"),
				O.EventLog.Contains(TEXT("45 src=11/Move.Acupressure delta=1 stat=Defense")));
	});

	// Fails with no random draw when all 7 stats are +6.
	FScenario AllMax{TEXT("Acupressure fails when all stats are +6"), TEXT("Move.Acupressure")};
	AllMax.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	for (uint8 Index = 0; Index <= static_cast<uint8>(EBattleStat::Evasion); ++Index)
	{
		AllMax.PlayerStartStages.Add({static_cast<EBattleStat>(Index), 6});
	}
	Check(*this, Fixture.Catalog, AllMax, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("failed"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("no random draw emitted"), O.EventLog.Contains(TEXT("14 src=")));
	});
	return true;
}

#endif

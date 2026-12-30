#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for Stockpile, Spit Up, and Swallow.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleStockpile.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorStockpileLayersTest,
	"PokemonSolarus.Battle.MoveBehavior.Stockpile.StockpileLayers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorStockpileLayersTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	const FConditionId StockpileId = FBattleStockpileRules::GetConditionId();

	// Stacks 1, 2, 3 raising Def & SpD each time; 4th use fails without raising stats.
	FScenario FourUses{TEXT("Stockpile stacks to 3 and 4th fails"), TEXT("Move.Stockpile")};
	FourUses.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	FourUses.Turns = 4;
	Check(*this, Fixture.Catalog, FourUses, [StockpileId](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("has Stockpile volatile"), O.PlayerVolatiles.Contains(StockpileId))
			&& T.TestEqual(TEXT("3 layers encoded"), FBattleStockpileRules::GetLayers(O.Forms.Get(PlayerBattler)), 3)
			&& T.TestEqual(TEXT("snapshot shows 3 layers"), O.PlayerObservedStockpileLayers, 3)
			&& T.TestEqual(TEXT("Def +3"), Stage(O.PlayerStages, EBattleStat::Defense), 3)
			&& T.TestEqual(TEXT("SpD +3"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 3)
			&& T.TestEqual(TEXT("4th use failed"), O.PlayerMoveFailures, 1);
	});

	// Partial raises: starting at +6 Def remembers 0 Def raises and 1 SpD raise, so Swallow reverts only SpD.
	FScenario Partial{TEXT("Stockpile reverts only actual raises"), TEXT("Move.Swallow")};
	Partial.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	Partial.PlayerStartStages = {{EBattleStat::Defense, 6}, {EBattleStat::SpecialDefense, 0}};
	Partial.Turns = 2;
	Partial.PlayerFirstTurnMove = TEXT("Move.Stockpile");
	Check(*this, Fixture.Catalog, Partial, [StockpileId](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Stockpile consumed"), O.PlayerVolatiles.Contains(StockpileId))
			&& T.TestEqual(TEXT("snapshot shows no layers"), O.PlayerObservedStockpileLayers, 0)
			&& T.TestEqual(TEXT("Def stayed +6"), Stage(O.PlayerStages, EBattleStat::Defense), 6)
			&& T.TestEqual(TEXT("SpD reverted to 0"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 0);
	});

	// Clears on switch-out.
	FScenario SwitchOut{TEXT("Stockpile clears on switch-out"), TEXT("Move.Stockpile")};
	SwitchOut.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	SwitchOut.bPlayerReserve = true;
	SwitchOut.PlayerSwitchTurn = 1;
	SwitchOut.PlayerSwitchBackTurn = 2;
	SwitchOut.Turns = 3;
	Check(*this, Fixture.Catalog, SwitchOut, [StockpileId](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Stockpile cleared"), O.PlayerVolatiles.Contains(StockpileId))
			&& T.TestEqual(TEXT("Def reset"), Stage(O.PlayerStages, EBattleStat::Defense), 0)
			&& T.TestEqual(TEXT("SpD reset"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSpitUpTest,
	"PokemonSolarus.Battle.MoveBehavior.Stockpile.SpitUp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSpitUpTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	const FConditionId StockpileId = FBattleStockpileRules::GetConditionId();

	// Fails at 0 layers (no damage, PP spent).
	FScenario ZeroLayers{TEXT("Spit Up fails at 0 Stockpile"), TEXT("Move.SpitUp")};
	ZeroLayers.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	Check(*this, Fixture.Catalog, ZeroLayers, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("no damage"), O.TargetDamageDealt, 0)
			&& T.TestEqual(TEXT("PP spent"), O.PlayerMovePPSpent, 1)
			&& T.TestFalse(TEXT("no accuracy draw"), O.EventLog.Contains(TEXT("15 src=11/")));
	});

	// Scales across 1, 2, 3 layers and consumes Stockpile / reverts Def & SpD.
	int32 Damages[3] = {0, 0, 0};
	for (int32 Layers = 1; Layers <= 3; ++Layers)
	{
		FScenario Release{TEXT("Spit Up scales with layers"), TEXT("Move.SpitUp")};
		Release.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
		Release.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 50};
		Release.Turns = Layers + 1;
		Release.PlayerFirstTurnMove = TEXT("Move.Stockpile");
		for (int32 I = 0; I < Layers; ++I)
		{
			Release.PlayerTurnMoves.Add(TEXT("Move.Stockpile"));
		}
		Release.PlayerTurnMoves.Add(TEXT("Move.SpitUp"));
		Check(*this, Fixture.Catalog, Release, [StockpileId, Layers, &Damages](FAutomationTestBase& T, const FOutcome& O)
		{
			Damages[Layers - 1] = O.TargetDamageDealt;
			return T.TestTrue(TEXT("dealt damage"), O.TargetDamageDealt > 0)
				&& T.TestFalse(TEXT("Stockpile consumed"), O.PlayerVolatiles.Contains(StockpileId))
				&& T.TestEqual(TEXT("Def reverted"), Stage(O.PlayerStages, EBattleStat::Defense), 0)
				&& T.TestEqual(TEXT("SpD reverted"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 0);
		});
	}
	TestTrue(TEXT("2 layers > 1 layer damage"), Damages[1] > Damages[0]);
	TestTrue(TEXT("3 layers > 2 layers damage"), Damages[2] > Damages[1]);

	// Still consumes Stockpile on miss, Protect, and Ghost immunity.
	const struct { const TCHAR* Label; FSide Opp; const TCHAR* OppMove; uint32 Acc; } ConsumeCases[] = {
		{TEXT("miss"), {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50}, TEXT("Move.Harden"), 99u},
		{TEXT("Protect"), {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200}, TEXT("Move.Protect"), 0u},
		{TEXT("Ghost immunity"), Ghost, TEXT("Move.Harden"), 0u}};
	for (const auto& Case : ConsumeCases)
	{
		FScenario Consume{Case.Label, TEXT("Move.SpitUp"), Case.OppMove};
		Consume.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 100};
		Consume.Opponent = Case.Opp;
		Consume.Dice.Accuracy = Case.Acc;
		if (Case.Acc == 99u)
		{
			// Spit Up has 100 accuracy, so give the target +1 Evasion to let roll 99 miss.
			Consume.OpponentStartStages = {{EBattleStat::Evasion, 1}};
		}
		Consume.Turns = 2;
		Consume.PlayerFirstTurnMove = TEXT("Move.Stockpile");
		Consume.PlayerTurnMoves = {TEXT("Move.Stockpile"), TEXT("Move.SpitUp")};
		Consume.OpponentTurnMoves = {TEXT("Move.Harden"), Case.OppMove};
		Check(*this, Fixture.Catalog, Consume, [StockpileId](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("no damage"), O.TargetDamageDealt, 0)
				&& T.TestFalse(TEXT("Stockpile consumed"), O.PlayerVolatiles.Contains(StockpileId))
				&& T.TestEqual(TEXT("Def reverted"), Stage(O.PlayerStages, EBattleStat::Defense), 0)
				&& T.TestEqual(TEXT("SpD reverted"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 0);
		});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSwallowTest,
	"PokemonSolarus.Battle.MoveBehavior.Stockpile.Swallow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSwallowTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	const FConditionId StockpileId = FBattleStockpileRules::GetConditionId();

	// Fails at 0 layers.
	FScenario ZeroLayers{TEXT("Swallow fails at 0 layers"), TEXT("Move.Swallow")};
	ZeroLayers.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	ZeroLayers.PlayerHPDivisor = 2;
	Check(*this, Fixture.Catalog, ZeroLayers, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("HP unchanged"), O.PlayerHPAfter, O.PlayerHPBefore);
	});

	// Heals Q12 25% / 50% / 100% across 1 / 2 / 3 layers and reverts Def/SpD.
	for (int32 Layers = 1; Layers <= 3; ++Layers)
	{
		FScenario Heal{TEXT("Swallow heals by layers"), TEXT("Move.Swallow")};
		Heal.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200, 1};
		Heal.Turns = Layers + 1;
		Heal.PlayerFirstTurnMove = TEXT("Move.Stockpile");
		for (int32 I = 0; I < Layers; ++I)
		{
			Heal.PlayerTurnMoves.Add(TEXT("Move.Stockpile"));
		}
		Heal.PlayerTurnMoves.Add(TEXT("Move.Swallow"));
		Check(*this, Fixture.Catalog, Heal, [StockpileId, Layers](FAutomationTestBase& T, const FOutcome& O)
		{
			const int32 Expected = FMath::Min(O.PlayerMaxHP,
				1 + FBattleStockpileRules::GetSwallowHealAmount(Layers, O.PlayerMaxHP));
			return T.TestEqual(TEXT("healed exact Q12 amount"), O.PlayerHPAfter, Expected)
				&& T.TestEqual(TEXT("no failure"), O.PlayerMoveFailures, 0)
				&& T.TestFalse(TEXT("Stockpile consumed"), O.PlayerVolatiles.Contains(StockpileId))
				&& T.TestEqual(TEXT("Def reverted"), Stage(O.PlayerStages, EBattleStat::Defense), 0)
				&& T.TestEqual(TEXT("SpD reverted"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 0);
		});
	}

	// At full HP with Stockpile > 0: emits EffectFailed, still consumes Stockpile & reverts Def/SpD,
	// and DidLastActionFail is true so Stomping Tantrum doubles on the next turn.
	FScenario FullHP{TEXT("Swallow at full HP fails and consumes Stockpile"), TEXT("Move.Swallow")};
	FullHP.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	FullHP.Turns = 2;
	FullHP.PlayerFirstTurnMove = TEXT("Move.Stockpile");
	FullHP.PlayerTurnMoves = {TEXT("Move.Stockpile"), TEXT("Move.Swallow")};
	Check(*this, Fixture.Catalog, FullHP, [StockpileId](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("EffectFailed emitted"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Stockpile consumed"), O.PlayerVolatiles.Contains(StockpileId))
			&& T.TestEqual(TEXT("Def reverted"), Stage(O.PlayerStages, EBattleStat::Defense), 0)
			&& T.TestEqual(TEXT("SpD reverted"), Stage(O.PlayerStages, EBattleStat::SpecialDefense), 0);
	});

	// Verify Stomping Tantrum after full-HP Swallow deals double damage compared to baseline.
	int32 BaselineTantrum = 0;
	int32 DoubledTantrum = 0;
	FScenario TantrumBase{TEXT("Stomping Tantrum baseline"), TEXT("Move.StompingTantrum"), TEXT("Move.Splash")};
	TantrumBase.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	Check(*this, Fixture.Catalog, TantrumBase, [&BaselineTantrum](FAutomationTestBase& T, const FOutcome& O)
	{
		BaselineTantrum = O.TargetDamageDealt;
		return T.TestTrue(TEXT("baseline damage > 0"), BaselineTantrum > 0);
	});

	FScenario TantrumDoubled{TEXT("Stomping Tantrum after full-HP Swallow"), TEXT("Move.StompingTantrum"), TEXT("Move.Splash")};
	TantrumDoubled.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	TantrumDoubled.Turns = 3;
	TantrumDoubled.PlayerFirstTurnMove = TEXT("Move.Stockpile");
	TantrumDoubled.PlayerSpareMove = TEXT("Move.Swallow");
	TantrumDoubled.PlayerTurnMoves = {TEXT("Move.Stockpile"), TEXT("Move.Swallow"), TEXT("Move.StompingTantrum")};
	Check(*this, Fixture.Catalog, TantrumDoubled, [&DoubledTantrum](FAutomationTestBase& T, const FOutcome& O)
	{
		DoubledTantrum = O.TargetDamageDealt;
		return T.TestTrue(TEXT("doubled damage > 0"), DoubledTantrum > 0);
	});
	TestTrue(TEXT("Stomping Tantrum doubled after full-HP Swallow"), DoubledTantrum >= BaselineTantrum * 2 - 2);
	return true;
}

#endif

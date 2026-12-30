#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for Rototiller and Venom Drench.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRototillerTest,
	"PokemonSolarus.Battle.MoveBehavior.FilteredStages.Rototiller",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRototillerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	// Boosts grounded Grass battlers on both sides; skips non-Grass and Air Balloon Grass.
	FSpreadScenario Mixed{TEXT("Rototiller boosts only grounded Grass battlers"), TEXT("Move.Rototiller")};
	Mixed.User = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 200};
	Mixed.Ally = FSide{TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 50};
	Mixed.Others = {TEXT("Species.Victreebel"), TEXT("Ability.Chlorophyll"), 50, 50};
	Mixed.OpponentRight = FSide{TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 50, INDEX_NONE, TEXT("Item.AirBalloon")};
	CheckSpread(*this, Fixture.Catalog, Mixed, [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		return T.TestEqual(TEXT("no failure"), O.UserMoveFailures, 0)
			&& T.TestEqual(TEXT("user Atk +1"), Stage(O.UserStages, EBattleStat::Attack), 1)
			&& T.TestEqual(TEXT("user SpA +1"), Stage(O.UserStages, EBattleStat::SpecialAttack), 1)
			&& T.TestEqual(TEXT("ally Snorlax skipped Atk"), Stage(O.Ally.Stages, EBattleStat::Attack), 0)
			&& T.TestEqual(TEXT("left foe Victreebel Atk +1"), Stage(O.OpponentLeft.Stages, EBattleStat::Attack), 1)
			&& T.TestEqual(TEXT("left foe Victreebel SpA +1"), Stage(O.OpponentLeft.Stages, EBattleStat::SpecialAttack), 1)
			&& T.TestEqual(TEXT("right foe AirBalloon Venusaur skipped Atk"), Stage(O.OpponentRight.Stages, EBattleStat::Attack), 0);
	});

	// Fails when no grounded Grass battler is active.
	FScenario None{TEXT("Rototiller fails with no grounded Grass"), TEXT("Move.Rototiller")};
	None.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 200};
	None.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Check(*this, Fixture.Catalog, None, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("failed"), O.PlayerMoveFailures, 1);
	});

	// Succeeds with EffectCapped when all grounded Grass battlers are already at +6/+6.
	FScenario Capped{TEXT("Rototiller caps at +6/+6 without failing"), TEXT("Move.Rototiller")};
	Capped.Player = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 200};
	Capped.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 50};
	Capped.PlayerStartStages = {{EBattleStat::Attack, 6}, {EBattleStat::SpecialAttack, 6}};
	Check(*this, Fixture.Catalog, Capped, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("no failure"), O.PlayerMoveFailures, 0)
			&& T.TestTrue(TEXT("EffectCapped emitted"), O.EventLog.Contains(TEXT("45 src=11/Move.Rototiller")));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorVenomDrenchTest,
	"PokemonSolarus.Battle.MoveBehavior.FilteredStages.VenomDrench",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorVenomDrenchTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture))
	{
		return false;
	}

	const FConditionId Poison = FBattleMajorStatusRules::GetPoisonId();
	const FConditionId Toxic = FBattleMajorStatusRules::GetToxicId();

	// Lowers Atk/SpA/Spe on Poison and Toxic targets.
	for (const TPair<const TCHAR*, FConditionId>& StatusCase :
		{TPair<const TCHAR*, FConditionId>(TEXT("Poison"), Poison), {TEXT("Toxic"), Toxic}})
	{
		FScenario Hit{StatusCase.Key, TEXT("Move.VenomDrench")};
		Hit.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 200};
		Hit.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
		Hit.OpponentStatus = StatusCase.Value;
		Check(*this, Fixture.Catalog, Hit, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("no failure"), O.PlayerMoveFailures, 0)
				&& T.TestEqual(TEXT("Atk -1"), Stage(O.TargetStages, EBattleStat::Attack), -1)
				&& T.TestEqual(TEXT("SpA -1"), Stage(O.TargetStages, EBattleStat::SpecialAttack), -1)
				&& T.TestEqual(TEXT("Spe -1"), Stage(O.TargetStages, EBattleStat::Speed), -1);
		});
	}

	// Fails on non-poisoned target.
	FScenario Healthy{TEXT("Venom Drench fails on healthy foe"), TEXT("Move.VenomDrench")};
	Healthy.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 200};
	Healthy.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	Check(*this, Fixture.Catalog, Healthy, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Atk 0"), Stage(O.TargetStages, EBattleStat::Attack), 0)
			&& T.TestEqual(TEXT("SpA 0"), Stage(O.TargetStages, EBattleStat::SpecialAttack), 0)
			&& T.TestEqual(TEXT("Spe 0"), Stage(O.TargetStages, EBattleStat::Speed), 0)
			&& T.TestTrue(TEXT("reported failure"), O.PlayerMoveFailures >= 1);
	});

	// Mixed Doubles spread: lowers only the poisoned foe.
	FSpreadScenario Spread{TEXT("Venom Drench mixed Doubles"), TEXT("Move.VenomDrench")};
	Spread.User = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 200};
	Spread.OpponentLeftStatus = Poison;
	CheckSpread(*this, Fixture.Catalog, Spread, [](FAutomationTestBase& T, const FSpreadOutcome& O)
	{
		return T.TestEqual(TEXT("poisoned foe Atk -1"), Stage(O.OpponentLeft.Stages, EBattleStat::Attack), -1)
			&& T.TestEqual(TEXT("poisoned foe SpA -1"), Stage(O.OpponentLeft.Stages, EBattleStat::SpecialAttack), -1)
			&& T.TestEqual(TEXT("poisoned foe Spe -1"), Stage(O.OpponentLeft.Stages, EBattleStat::Speed), -1)
			&& T.TestEqual(TEXT("healthy foe Atk 0"), Stage(O.OpponentRight.Stages, EBattleStat::Attack), 0)
			&& T.TestEqual(TEXT("ally Atk 0"), Stage(O.Ally.Stages, EBattleStat::Attack), 0);
	});

	// Blocked by Protect and Substitute.
	FScenario Protected{TEXT("Venom Drench blocked by Protect"), TEXT("Move.VenomDrench"), TEXT("Move.Protect")};
	Protected.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 50};
	Protected.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Protected.OpponentStatus = Poison;
	Check(*this, Fixture.Catalog, Protected, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Atk 0"), Stage(O.TargetStages, EBattleStat::Attack), 0);
	});

	FScenario Sub{TEXT("Venom Drench blocked by Substitute"), TEXT("Move.VenomDrench"), TEXT("Move.Substitute")};
	Sub.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 50};
	Sub.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	Sub.OpponentStatus = Poison;
	Check(*this, Fixture.Catalog, Sub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Atk 0"), Stage(O.TargetStages, EBattleStat::Attack), 0);
	});

	// Blocked by Clear Body, partially blocked by Hyper Cutter, triggers Defiant and Competitive.
	FScenario ClearBody{TEXT("Venom Drench blocked by Clear Body"), TEXT("Move.VenomDrench")};
	ClearBody.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 200};
	ClearBody.Opponent = {TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 50};
	ClearBody.OpponentStatus = Poison;
	Check(*this, Fixture.Catalog, ClearBody, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Atk 0"), Stage(O.TargetStages, EBattleStat::Attack), 0)
			&& T.TestEqual(TEXT("SpA 0"), Stage(O.TargetStages, EBattleStat::SpecialAttack), 0)
			&& T.TestEqual(TEXT("Spe 0"), Stage(O.TargetStages, EBattleStat::Speed), 0);
	});

	FScenario HyperCutter{TEXT("Venom Drench partially blocked by Hyper Cutter"), TEXT("Move.VenomDrench")};
	HyperCutter.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 200};
	HyperCutter.Opponent = {TEXT("Species.Krabby"), TEXT("Ability.HyperCutter"), 50, 50};
	HyperCutter.OpponentStatus = Poison;
	Check(*this, Fixture.Catalog, HyperCutter, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Atk 0"), Stage(O.TargetStages, EBattleStat::Attack), 0)
			&& T.TestEqual(TEXT("SpA -1"), Stage(O.TargetStages, EBattleStat::SpecialAttack), -1)
			&& T.TestEqual(TEXT("Spe -1"), Stage(O.TargetStages, EBattleStat::Speed), -1);
	});

	FScenario Defiant{TEXT("Venom Drench triggers Defiant"), TEXT("Move.VenomDrench")};
	Defiant.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 200};
	Defiant.Opponent = {TEXT("Species.Primeape"), TEXT("Ability.Defiant"), 50, 50};
	Defiant.OpponentStatus = Poison;
	Check(*this, Fixture.Catalog, Defiant, [](FAutomationTestBase& T, const FOutcome& O)
	{
		// Three drops (-1 Atk, -1 SpA, -1 Spe) each trigger Defiant (+2 Atk) -> net +5 Atk.
		return T.TestEqual(TEXT("Defiant raised Atk to +5"), Stage(O.TargetStages, EBattleStat::Attack), 5);
	});

	FScenario Competitive{TEXT("Venom Drench triggers Competitive"), TEXT("Move.VenomDrench")};
	Competitive.Player = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 200};
	Competitive.Opponent = {TEXT("Species.Jigglypuff"), TEXT("Ability.Competitive"), 50, 50};
	Competitive.OpponentStatus = Poison;
	Check(*this, Fixture.Catalog, Competitive, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Competitive raised SpA to +5"), Stage(O.TargetStages, EBattleStat::SpecialAttack), 5);
	});
	return true;
}

#endif

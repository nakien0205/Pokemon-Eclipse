#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 6 MoveBehavior rows: abilities that heal their holder or shorten its status,
// Gen VII rules. Natural Cure and Regenerator act on leaving the field, Shed Skin, Hydration,
// and Rain Dish at the end of the turn, Early Bird on each sleeping action.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorRecoveryAbilityPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	inline const FSide CloudNine = {TEXT("Species.Golduck"), TEXT("Ability.CloudNine"), 50, 100};

	void CheckTargetStatus(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario, const FConditionId& Expected)
	{
		Check(Test, Catalog, Scenario, [&Scenario, &Expected](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(FString::Printf(TEXT("%s: the target's status is as expected"), Scenario.Label),
					O.TargetMajorStatus == Expected);
			});
	}

	/** The player's first battler leaves by its own choice, then by the opponent's Roar. */
	void CheckBothSwitchOuts(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario, TFunctionRef<bool(FAutomationTestBase&, const FOutcome&)> Expect)
	{
		FScenario Voluntary = Scenario;
		Voluntary.PlayerSwitchTurn = 0;
		FScenario Forced = Scenario;
		Forced.OpponentMove = TEXT("Move.Roar");
		for (const FScenario& Row : {Voluntary, Forced})
		{
			Check(Test, Catalog, Row, [&Expect](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(TEXT("The battler left the field"), O.SwitchEvents, 1) && Expect(T, O);
				});
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorNaturalCureTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.NaturalCure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorNaturalCureTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRecoveryAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	for (const FConditionId& Status : {FBattleMajorStatusRules::GetBurnId(), FBattleMajorStatusRules::GetToxicId()})
	{
		FScenario Cure{TEXT("Natural Cure holder leaves with a status"), TEXT("Move.Harden")};
		Cure.Player = {TEXT("Species.Chansey"), TEXT("Ability.NaturalCure"), 50, 100};
		Cure.PlayerStatus = Status;
		Cure.bPlayerReserve = true;
		CheckBothSwitchOuts(*this, Catalog, Cure, [](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestFalse(TEXT("The status is cured"), O.PlayerMajorStatus.IsValid()); });

		FScenario Other = Cure;
		Other.Label = TEXT("Serene Grace holder leaves with a status");
		Other.Player.Ability = TEXT("Ability.SereneGrace");
		CheckBothSwitchOuts(*this, Catalog, Other, [&Status](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestTrue(TEXT("The status stays"), O.PlayerMajorStatus == Status); });
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRegeneratorTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Regenerator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRegeneratorTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRecoveryAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Heal{TEXT("Regenerator holder leaves at half HP"), TEXT("Move.Harden")};
	Heal.Player = {TEXT("Species.Slowbro"), TEXT("Ability.Regenerator"), 50, 100};
	Heal.PlayerHPDivisor = 2;
	Heal.bPlayerReserve = true;
	CheckBothSwitchOuts(*this, Catalog, Heal, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("1/3 of maximum HP regained"), O.PlayerHPAfter, O.PlayerHPBefore + O.PlayerMaxHP / 3); });

	FScenario Full = Heal;
	Full.Label = TEXT("Regenerator holder leaves at full HP");
	Full.PlayerHPDivisor = 0;
	CheckBothSwitchOuts(*this, Catalog, Full, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("HP is capped at the maximum"), O.PlayerHPAfter, O.PlayerMaxHP); });

	FScenario Other = Heal;
	Other.Label = TEXT("Oblivious holder leaves at half HP");
	Other.Player.Ability = TEXT("Ability.Oblivious");
	CheckBothSwitchOuts(*this, Catalog, Other, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("No HP regained"), O.PlayerHPAfter, O.PlayerHPBefore); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorEndTurnCureTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.EndTurnStatusCure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorEndTurnCureTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRecoveryAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// The cure comes before the burn's own damage, so a cured target loses no HP.
	FScenario ShedSkin{TEXT("Shed Skin draws its cure"), TEXT("Move.WillOWisp")};
	ShedSkin.Opponent = {TEXT("Species.Dratini"), TEXT("Ability.ShedSkin"), 50, 50};
	ShedSkin.bResolveLastEndTurn = true;
	Check(*this, Catalog, ShedSkin, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("The burn is cured"), O.TargetMajorStatus.IsValid())
				&& T.TestEqual(TEXT("The burn dealt no damage"), O.TargetHPLost, 0);
		});
	for (const uint32 Draw : {1u, 2u})
	{
		FScenario NoCure = ShedSkin;
		NoCure.Label = TEXT("Shed Skin misses its cure");
		NoCure.Dice.OtherDraws = {{TEXT("Rule.Ability.ShedSkin"), Draw}};
		Check(*this, Catalog, NoCure, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("The burn stays"), O.TargetMajorStatus == FBattleMajorStatusRules::GetBurnId())
					&& T.TestEqual(TEXT("The burn deals 1/16"), O.TargetHPLost, O.TargetMaxHP / 16);
			});
	}

	FScenario Hydration{TEXT("Hydration in rain"), TEXT("Move.ThunderWave")};
	Hydration.PlayerFirstTurnMove = TEXT("Move.RainDance");
	Hydration.Opponent = {TEXT("Species.Dewgong"), TEXT("Ability.Hydration"), 50, 50};
	Hydration.Turns = 2;
	Hydration.bResolveLastEndTurn = true;
	CheckTargetStatus(*this, Catalog, Hydration, FConditionId());

	FScenario Dry = Hydration;
	Dry.Label = TEXT("Hydration without rain");
	Dry.PlayerFirstTurnMove = TEXT("Move.Harden");
	CheckTargetStatus(*this, Catalog, Dry, FBattleMajorStatusRules::GetParalysisId());

	FScenario Suppressed = Hydration;
	Suppressed.Label = TEXT("Hydration in rain that Cloud Nine suppresses");
	Suppressed.Player = CloudNine;
	CheckTargetStatus(*this, Catalog, Suppressed, FBattleMajorStatusRules::GetParalysisId());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRainDishTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.RainDish",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRainDishTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRecoveryAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckHeal = [this, &Catalog](const FScenario& Scenario, const int32 Divisor)
	{
		Check(*this, Catalog, Scenario, [Divisor](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("End-of-turn HP regained"), O.TargetHPAfter - O.TargetHPBeforeEndTurn,
					Divisor > 0 ? O.TargetMaxHP / Divisor : 0);
			});
	};
	FScenario RainDish{TEXT("Rain Dish in rain"), TEXT("Move.Tackle")};
	RainDish.PlayerFirstTurnMove = TEXT("Move.RainDance");
	RainDish.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.RainDish"), 50, 50};
	RainDish.Turns = 2;
	RainDish.bResolveLastEndTurn = true;
	CheckHeal(RainDish, 16);

	FScenario Dry = RainDish;
	Dry.Label = TEXT("Rain Dish without rain");
	Dry.PlayerFirstTurnMove = TEXT("Move.Harden");
	CheckHeal(Dry, 0);

	FScenario Suppressed = RainDish;
	Suppressed.Label = TEXT("Rain Dish in rain that Cloud Nine suppresses");
	Suppressed.Player = CloudNine;
	CheckHeal(Suppressed, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorEarlyBirdTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.EarlyBird",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorEarlyBirdTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRecoveryAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// The longest sleep is four sleep turns; later Spores fail against a sleeping target.
	const FString SleepPurpose = FBattleMajorStatusRules::GetSleepDurationPurpose().GetName().ToString();
	const auto CheckActs = [this, &Catalog, &SleepPurpose](
		const TCHAR* Label, const TCHAR* Ability, const int32 Turns, const bool bActs)
	{
		FScenario Sleep{Label, TEXT("Move.Spore")};
		Sleep.Opponent = {TEXT("Species.Kangaskhan"), Ability, 50, 50};
		Sleep.Turns = Turns;
		Sleep.Dice.OtherDraws = {{*SleepPurpose, Maximum}};
		Check(*this, Catalog, Sleep, [bActs](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("The target acts on the last turn"), O.bTargetUsedMoveLastTurn, bActs); });
	};
	CheckActs(TEXT("Early Bird, turn 1"), TEXT("Ability.EarlyBird"), 1, false);
	CheckActs(TEXT("Early Bird, turn 2"), TEXT("Ability.EarlyBird"), 2, true);
	CheckActs(TEXT("Scrappy, turn 3"), TEXT("Ability.Scrappy"), 3, false);
	CheckActs(TEXT("Scrappy, turn 4"), TEXT("Ability.Scrappy"), 4, true);
	return true;
}

#endif

#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 8 MoveBehavior rows: abilities that act in Hail (Gen VII rules). Ice Body heals
// its holder, Snow Cloak lowers the accuracy of moves aimed at its holder, and both, like
// Overcoat, stop the hail damage. Ice Body and Snow Cloak also act in the Gen IX Snow. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorHailAbilityPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	inline const FSide CloudNine = {TEXT("Species.Golduck"), TEXT("Ability.CloudNine"), 50, 100};
	inline const FSide MoldBreaker = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorIceBodyTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.IceBody",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorIceBodyTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHailAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	/** Expected end-of-turn HP change in 1/16 of the holder's maximum, after a Tackle in the weather. */
	const auto CheckResidual = [this, &Catalog](const TCHAR* Label, const TCHAR* Species, const TCHAR* Ability,
		const TCHAR* FirstMove, const FSide& Player, const int32 Sixteenths, const int32 Activations)
	{
		FScenario Scenario{Label, TEXT("Move.Tackle")};
		Scenario.PlayerFirstTurnMove = FirstMove;
		Scenario.Player = Player;
		Scenario.Opponent = {Species, Ability, 50, 50};
		Scenario.Turns = 2;
		Scenario.bResolveLastEndTurn = true;
		Check(*this, Catalog, Scenario, [Sixteenths, Activations](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("End-of-turn HP change"), O.TargetHPAfter - O.TargetHPBeforeEndTurn,
						Sixteenths * (O.TargetMaxHP / 16))
					&& T.TestEqual(TEXT("Ice Body activations"),
						O.Abilities.CountActivations(OpponentBattler, TEXT("Ability.IceBody")), Activations);
			});
	};
	const FSide Charizard;
	// The first hail turn finds Seel at full HP: neither damage nor healing.
	CheckResidual(TEXT("Ice Body on a Water type"), TEXT("Species.Seel"), TEXT("Ability.IceBody"), TEXT("Move.Hail"), Charizard, 1, 1);
	CheckResidual(TEXT("Ice Body on an Ice type"), TEXT("Species.Dewgong"), TEXT("Ability.IceBody"), TEXT("Move.Hail"), Charizard, 1, 1);
	CheckResidual(TEXT("Hail damages Hydration Seel"), TEXT("Species.Seel"), TEXT("Ability.Hydration"), TEXT("Move.Hail"), Charizard, -1, 0);
	CheckResidual(TEXT("Ice Body in clear weather"), TEXT("Species.Seel"), TEXT("Ability.IceBody"), TEXT("Move.Harden"), Charizard, 0, 0);
	CheckResidual(TEXT("Ice Body in suppressed hail"), TEXT("Species.Seel"), TEXT("Ability.IceBody"), TEXT("Move.Hail"), CloudNine, 0, 0);
	CheckResidual(TEXT("Ice Body in snow"), TEXT("Species.Seel"), TEXT("Ability.IceBody"), TEXT("Move.Snowscape"), Charizard, 1, 1);
	CheckResidual(TEXT("Hydration Seel in snow"), TEXT("Species.Seel"), TEXT("Ability.Hydration"), TEXT("Move.Snowscape"), Charizard, 0, 0);
	CheckResidual(TEXT("Ice Body in suppressed snow"), TEXT("Species.Seel"), TEXT("Ability.IceBody"), TEXT("Move.Snowscape"), CloudNine, 0, 0);
	CheckResidual(TEXT("Ice Body in rain"), TEXT("Species.Seel"), TEXT("Ability.IceBody"), TEXT("Move.RainDance"), Charizard, 0, 0);

	int32 HPDelta = 0;
	TestTrue(TEXT("Suppressed Ice Body resolves"), FBattleAbilityRules::TryGetIceBodyWeatherHPDelta(
		FBattleAbilityRules::GetIceBodyId(), true, true, 50, 160, HPDelta));
	TestEqual(TEXT("Suppressed Ice Body does not heal"), HPDelta, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSnowCloakTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.SnowCloak",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSnowCloakTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHailAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	/** Tackle (100 accuracy) against Articuno on the second turn; draws below the accuracy hit. */
	const auto CheckTackle = [this, &Catalog](const TCHAR* Label, const TCHAR* Ability,
		const TCHAR* FirstMove, const FSide& Player, const uint32 AccuracyDraw, const bool bHits)
	{
		FScenario Scenario{Label, TEXT("Move.Tackle")};
		Scenario.PlayerFirstTurnMove = FirstMove;
		Scenario.Player = Player;
		Scenario.Opponent = {TEXT("Species.Articuno"), Ability, 50, 50};
		Scenario.Turns = 2;
		Scenario.Dice.Accuracy = AccuracyDraw;
		Check(*this, Catalog, Scenario, [bHits](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(TEXT("Tackle hits"), O.TargetDamageDealt > 0, bHits); });
	};
	const FSide Charizard;
	CheckTackle(TEXT("Snow Cloak in hail, draw 79"), TEXT("Ability.SnowCloak"), TEXT("Move.Hail"), Charizard, 79, true);
	CheckTackle(TEXT("Snow Cloak in hail, draw 80"), TEXT("Ability.SnowCloak"), TEXT("Move.Hail"), Charizard, 80, false);
	CheckTackle(TEXT("Pressure in hail"), TEXT("Ability.Pressure"), TEXT("Move.Hail"), Charizard, 80, true);
	CheckTackle(TEXT("Snow Cloak in clear weather"), TEXT("Ability.SnowCloak"), TEXT("Move.Harden"), Charizard, 80, true);
	CheckTackle(TEXT("Snow Cloak in a sandstorm"), TEXT("Ability.SnowCloak"), TEXT("Move.Sandstorm"), Charizard, 80, true);
	CheckTackle(TEXT("Mold Breaker ignores Snow Cloak"), TEXT("Ability.SnowCloak"), TEXT("Move.Hail"), MoldBreaker, 80, true);
	CheckTackle(TEXT("Snow Cloak in suppressed hail"), TEXT("Ability.SnowCloak"), TEXT("Move.Hail"), CloudNine, 80, true);
	CheckTackle(TEXT("Snow Cloak in snow, draw 79"), TEXT("Ability.SnowCloak"), TEXT("Move.Snowscape"), Charizard, 79, true);
	CheckTackle(TEXT("Snow Cloak in snow, draw 80"), TEXT("Ability.SnowCloak"), TEXT("Move.Snowscape"), Charizard, 80, false);
	CheckTackle(TEXT("Pressure in snow"), TEXT("Ability.Pressure"), TEXT("Move.Snowscape"), Charizard, 80, true);
	CheckTackle(TEXT("Mold Breaker ignores Snow Cloak in snow"), TEXT("Ability.SnowCloak"), TEXT("Move.Snowscape"), MoldBreaker, 80, true);
	CheckTackle(TEXT("Snow Cloak in suppressed snow"), TEXT("Ability.SnowCloak"), TEXT("Move.Snowscape"), CloudNine, 80, true);

	// Every catalog holder is an Ice type, which hail never damages, so the residual rule is checked directly.
	const FAbilityId SnowCloak = FBattleAbilityRules::GetSnowCloakId();
	TestTrue(TEXT("Snow Cloak stops hail damage"), FBattleAbilityRules::ShouldHailAbilityPreventResidual(SnowCloak, false, true));
	TestFalse(TEXT("Suppressed Snow Cloak does not"), FBattleAbilityRules::ShouldHailAbilityPreventResidual(SnowCloak, true, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorOvercoatHailTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.OvercoatHail",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorOvercoatHailTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHailAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	for (const TCHAR* Ability : {TEXT("Ability.Overcoat"), TEXT("Ability.ShellArmor")})
	{
		const bool bOvercoat = FCString::Strcmp(Ability, TEXT("Ability.Overcoat")) == 0;
		FScenario Hail{Ability, TEXT("Move.Hail")};
		Hail.Opponent = {TEXT("Species.Shellder"), Ability, 50, 50};
		Hail.bResolveLastEndTurn = true;
		Check(*this, Catalog, Hail, [bOvercoat](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Shellder's HP lost to hail"), O.TargetHPLost, bOvercoat ? 0 : O.TargetMaxHP / 16)
					&& T.TestEqual(TEXT("Overcoat activations"),
						O.Abilities.CountActivations(OpponentBattler, TEXT("Ability.Overcoat")), bOvercoat ? 1 : 0);
			});
	}
	return true;
}

#endif

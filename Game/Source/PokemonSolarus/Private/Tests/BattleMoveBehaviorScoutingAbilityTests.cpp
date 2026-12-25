#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 7 MoveBehavior rows: entry abilities that read the opponents, Gen VII rules.
// Frisk reveals held items, Forewarn the strongest move, Anticipation shudders at a threat.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorScoutingAbilityPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	inline const FSide Forewarn = {TEXT("Species.Hypno"), TEXT("Ability.Forewarn"), 50, 100};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFriskTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Frisk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFriskTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScoutingAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckFrisk = [this, &Catalog](const TCHAR* Label, const TCHAR* Ability, const TCHAR* Item, const TArray<FName>& Revealed)
	{
		FScenario Scenario{Label, TEXT("Move.Harden")};
		Scenario.Player = {TEXT("Species.Wigglytuff"), Ability, 50, 100};
		Scenario.Opponent.HeldItem = Item;
		Check(*this, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(FString::Printf(TEXT("%s: revealed items"), Label), O.Abilities.RevealedItems == Revealed)
					&& T.TestEqual(FString::Printf(TEXT("%s: activations"), Label),
						O.Abilities.CountActivations(PlayerBattler, TEXT("Ability.Frisk")), Revealed.Num());
			});
	};
	CheckFrisk(TEXT("An item holder"), TEXT("Ability.Frisk"), TEXT("Item.Leftovers"), {FName(TEXT("Item.Leftovers"))});
	CheckFrisk(TEXT("An empty-handed opponent"), TEXT("Ability.Frisk"), nullptr, {});
	CheckFrisk(TEXT("Cute Charm reveals nothing"), TEXT("Ability.CuteCharm"), TEXT("Item.Leftovers"), {});

	FSpreadScenario Double{TEXT("Two item holders"), TEXT("Move.Harden")};
	Double.User = {TEXT("Species.Wigglytuff"), TEXT("Ability.Frisk"), 50, 200};
	Double.Others.HeldItem = TEXT("Item.Leftovers");
	CheckSpread(*this, Catalog, Double, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Both opponents' items are revealed, not the ally's"), O.Abilities.RevealedItems.Num(), 2)
				&& T.TestEqual(TEXT("One activation"), O.Abilities.CountActivations(PlayerBattler, TEXT("Ability.Frisk")), 1);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorForewarnTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Forewarn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorForewarnTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScoutingAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const TCHAR* Purpose = TEXT("Rule.Ability.Forewarn");
	const auto CheckMoves = [this, &Catalog](const FScenario& Scenario, const TArray<FName>& Revealed)
	{
		Check(*this, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(FString::Printf(TEXT("%s: revealed moves"), Scenario.Label), O.Abilities.RevealedMoves == Revealed);
			});
	};
	const auto MakeRow = [](const TCHAR* Label, const TCHAR* First, const TCHAR* Second)
	{
		FScenario Scenario{Label, TEXT("Move.Harden")};
		Scenario.Player = Forewarn;
		Scenario.OpponentMove = First;
		Scenario.OpponentSpareMove = Second;
		return Scenario;
	};
	const FName Thunderbolt(TEXT("Move.Thunderbolt"));
	CheckMoves(MakeRow(TEXT("The stronger move"), TEXT("Move.Tackle"), TEXT("Move.HydroPump")), {FName(TEXT("Move.HydroPump"))});
	CheckMoves(MakeRow(TEXT("One-hit knockouts count as 150"), TEXT("Move.HydroPump"), TEXT("Move.Fissure")), {FName(TEXT("Move.Fissure"))});
	CheckMoves(MakeRow(TEXT("Level damage counts as 80"), TEXT("Move.Tackle"), TEXT("Move.SeismicToss")), {FName(TEXT("Move.SeismicToss"))});
	CheckMoves(MakeRow(TEXT("Status moves are never revealed"), TEXT("Move.Harden"), TEXT("Move.Growl")), {});

	FScenario Tie = MakeRow(TEXT("Equal moves: first draw"), TEXT("Move.Flamethrower"), TEXT("Move.Thunderbolt"));
	Tie.Dice.OtherDraws = {{Purpose, 0}};
	CheckMoves(Tie, {FName(TEXT("Move.Flamethrower"))});
	Tie.Label = TEXT("Equal moves: second draw");
	Tie.Dice.OtherDraws = {{Purpose, 1}};
	CheckMoves(Tie, {Thunderbolt});

	// The draw also works when the holder enters by its own switch or is dragged in.
	FScenario Switch = Tie;
	Switch.Label = TEXT("Equal moves on a switch");
	Switch.Player = Bulky;
	Switch.bPlayerReserve = true;
	Switch.PlayerReserve = Forewarn;
	Switch.PlayerSwitchTurn = 0;
	CheckMoves(Switch, {Thunderbolt});
	FScenario Dragged{TEXT("Equal moves when dragged in"), TEXT("Move.Roar")};
	Dragged.PlayerFirstTurnMove = TEXT("Move.Flamethrower");
	Dragged.PlayerSpareMove = TEXT("Move.Thunderbolt");
	Dragged.Turns = 2;
	Dragged.bOpponentReserve = true;
	Dragged.OpponentReserve = Forewarn;
	Dragged.Dice.OtherDraws = {{Purpose, 1}};
	CheckMoves(Dragged, {Thunderbolt});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAnticipationTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Anticipation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAnticipationTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScoutingAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckShudder = [this, &Catalog](const TCHAR* Label, const TCHAR* Ability, const TCHAR* OpponentMove, const int32 Activations)
	{
		FScenario Scenario{Label, TEXT("Move.Harden")};
		Scenario.Player = {TEXT("Species.Eevee"), Ability, 50, 100};
		Scenario.OpponentMove = OpponentMove;
		Check(*this, Catalog, Scenario, [Label, Activations](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString::Printf(TEXT("%s: activations"), Label),
						O.Abilities.CountActivations(PlayerBattler, TEXT("Ability.Anticipation")), Activations)
					&& T.TestTrue(TEXT("The move itself stays hidden"), O.Abilities.RevealedMoves.IsEmpty());
			});
	};
	const TCHAR* Anticipation = TEXT("Ability.Anticipation");
	CheckShudder(TEXT("A super-effective move"), Anticipation, TEXT("Move.KarateChop"), 1);
	CheckShudder(TEXT("A neutral move"), Anticipation, TEXT("Move.Tackle"), 0);
	CheckShudder(TEXT("A status move"), Anticipation, TEXT("Move.Growl"), 0);
	CheckShudder(TEXT("A neutral one-hit knockout move"), Anticipation, TEXT("Move.Guillotine"), 1);
	CheckShudder(TEXT("Adaptability"), TEXT("Ability.Adaptability"), TEXT("Move.KarateChop"), 0);
	return true;
}

#endif

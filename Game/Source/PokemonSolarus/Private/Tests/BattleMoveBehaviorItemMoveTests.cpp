#if WITH_DEV_AUTOMATION_TESTS

// Batch 25 MoveBehavior rows for the data-only moves: Pay Day, Covet (Thief's effect), and Switcheroo
// (Trick's effect). Ability interactions are covered by Thief and Trick, which share the effects.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorItemMoveTest,
	"PokemonSolarus.Battle.MoveBehavior.ItemMove",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorItemMoveTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPowerPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const TCHAR* const Orb = TEXT("Item.LifeOrb");
	const TCHAR* const Food = TEXT("Item.Leftovers");
	const auto CheckItems = [&](const TCHAR* Label, const TCHAR* Move, const TCHAR* PlayerItem,
		const TCHAR* TargetItem, const FName PlayerAfter, const FName TargetAfter)
	{
		FScenario Scenario{Label, Move};
		Scenario.Player.HeldItem = PlayerItem;
		Scenario.Opponent.HeldItem = TargetItem;
		Check(*this, Fixture.Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(*FString::Printf(TEXT("%s: the user's item"), Label), O.PlayerItem, PlayerAfter)
					&& T.TestEqual(*FString::Printf(TEXT("%s: the target's item"), Label), O.TargetItem, TargetAfter);
			});
	};
	const TCHAR* const Covet = TEXT("Move.Covet");
	const TCHAR* const Switcheroo = TEXT("Move.Switcheroo");
	CheckItems(TEXT("Covet steals"), Covet, nullptr, Food, FName(Food), NAME_None);
	CheckItems(TEXT("Covet with an item of its own"), Covet, Orb, Food, FName(Orb), FName(Food));
	CheckItems(TEXT("Switcheroo swaps"), Switcheroo, Orb, Food, FName(Food), FName(Orb));
	CheckItems(TEXT("Switcheroo takes for nothing"), Switcheroo, nullptr, Food, FName(Food), NAME_None);
	return CheckPowers(*this, {
		{TEXT("no item to take"), Covet, 60},
		{TEXT("an ordinary hit"), TEXT("Move.PayDay"), 40}});
}

#endif

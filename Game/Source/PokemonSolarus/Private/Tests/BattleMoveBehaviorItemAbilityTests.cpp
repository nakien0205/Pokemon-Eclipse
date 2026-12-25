#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 7 MoveBehavior rows: abilities about held items, Gen VII rules. Sticky Hold
// keeps the item, Unburden speeds up after losing it, Harvest and Pickup gain one at the end
// of the turn, Unnerve stops opponents from eating Berries.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorItemAbilityPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	/** The same side holding an item. */
	FSide Holding(FSide Side, const TCHAR* Item)
	{
		Side.HeldItem = Item;
		return Side;
	}

	inline const FName Leftovers(TEXT("Item.Leftovers"));
	inline const FName LifeOrb(TEXT("Item.LifeOrb"));
	inline const FName Sitrus(TEXT("Item.SitrusBerry"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorStickyHoldTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.StickyHold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorStickyHoldTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorItemAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const FSide Sticky = {TEXT("Species.Muk"), TEXT("Ability.StickyHold"), 50, 50};
	const FSide Plain = {TEXT("Species.Muk"), TEXT("Ability.Stench"), 50, 50};
	const FSide Attacker = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 100};
	const FSide MoldBreaker = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 100};
	const auto CheckItems = [this, &Catalog](const TCHAR* Label, const TCHAR* Move, const FSide& Player,
		const FSide& Opponent, const FName PlayerItem, const FName TargetItem, const int32 Activations)
	{
		int32 Damage = 0;
		FScenario Scenario{Label, Move};
		Scenario.Player = Player;
		Scenario.Opponent = Opponent;
		Check(*this, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				Damage = O.TargetHPLost;
				return T.TestEqual(FString::Printf(TEXT("%s: the user's item"), Label), O.PlayerItem, PlayerItem)
					&& T.TestEqual(FString::Printf(TEXT("%s: the target's item"), Label), O.TargetItem, TargetItem)
					&& T.TestEqual(FString::Printf(TEXT("%s: activations"), Label),
						O.Abilities.CountActivations(OpponentBattler, TEXT("Ability.StickyHold")), Activations);
			});
		return Damage;
	};
	const TCHAR* Orb = TEXT("Item.LifeOrb");
	const TCHAR* Food = TEXT("Item.Leftovers");
	const int32 KeptDamage = CheckItems(TEXT("Knock Off against Sticky Hold"), TEXT("Move.KnockOff"),
		Attacker, Holding(Sticky, Food), NAME_None, Leftovers, 1);
	const int32 TakenDamage = CheckItems(TEXT("Knock Off against Stench"), TEXT("Move.KnockOff"),
		Attacker, Holding(Plain, Food), NAME_None, NAME_None, 0);
	TestTrue(TEXT("Knock Off keeps its damage boost"), KeptDamage > 0 && KeptDamage == TakenDamage);
	CheckItems(TEXT("Mold Breaker Knock Off"), TEXT("Move.KnockOff"),
		MoldBreaker, Holding(Sticky, Food), NAME_None, NAME_None, 0);
	CheckItems(TEXT("Thief against Sticky Hold"), TEXT("Move.Thief"),
		Attacker, Holding(Sticky, Food), NAME_None, Leftovers, 1);
	CheckItems(TEXT("Thief against Stench"), TEXT("Move.Thief"),
		Attacker, Holding(Plain, Food), Leftovers, NAME_None, 0);
	CheckItems(TEXT("Trick against Sticky Hold"), TEXT("Move.Trick"),
		Holding(Attacker, Orb), Holding(Sticky, Food), LifeOrb, Leftovers, 1);
	CheckItems(TEXT("Trick against Stench"), TEXT("Move.Trick"),
		Holding(Attacker, Orb), Holding(Plain, Food), Leftovers, LifeOrb, 0);
	CheckItems(TEXT("Trick gives an empty-handed Sticky Hold an item"), TEXT("Move.Trick"),
		Holding(Attacker, Orb), Sticky, NAME_None, LifeOrb, 0);
	CheckItems(TEXT("Sticky Hold's own Trick"), TEXT("Move.Trick"),
		Holding(Sticky, Orb), Holding(Bulky, Food), Leftovers, LifeOrb, 0);
	TestFalse(TEXT("A knocked-out holder keeps nothing"),
		FBattleAbilityRules::ShouldStickyHoldKeepItem(FBattleAbilityRules::GetStickyHoldId(), false, false, true, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorUnburdenTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Unburden",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorUnburdenTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorItemAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// The opponent (Speed 100) moves first unless the holder (Speed 60) is doubled.
	const auto MakeRow = [](const TCHAR* Label, const TCHAR* Ability, const TCHAR* Item, const TCHAR* OpponentMove)
	{
		FScenario Scenario{Label, TEXT("Move.Tackle")};
		Scenario.OpponentMove = OpponentMove;
		Scenario.Player = {TEXT("Species.Hitmonlee"), Ability, 50, 60};
		Scenario.Player.HeldItem = Item;
		Scenario.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};
		Scenario.Turns = 2;
		return Scenario;
	};
	const auto CheckFirst = [this, &Catalog](const FScenario& Scenario, const bool bFirst)
	{
		Check(*this, Catalog, Scenario, [&Scenario, bFirst](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString::Printf(TEXT("%s: the holder moves first"), Scenario.Label),
					O.bPlayerMovedFirstLastTurn, bFirst);
			});
	};
	const TCHAR* Unburden = TEXT("Ability.Unburden");
	const TCHAR* Food = TEXT("Item.Leftovers");
	CheckFirst(MakeRow(TEXT("Item knocked off"), Unburden, Food, TEXT("Move.KnockOff")), true);
	CheckFirst(MakeRow(TEXT("Item knocked off a Reckless holder"), TEXT("Ability.Reckless"), Food, TEXT("Move.KnockOff")), false);
	CheckFirst(MakeRow(TEXT("Item stolen"), Unburden, Food, TEXT("Move.Thief")), true);
	CheckFirst(MakeRow(TEXT("Item still held"), Unburden, Food, TEXT("Move.Tackle")), false);
	CheckFirst(MakeRow(TEXT("Never held an item"), Unburden, nullptr, TEXT("Move.KnockOff")), false);

	FScenario Eaten = MakeRow(TEXT("Berry eaten"), Unburden, TEXT("Item.SitrusBerry"), TEXT("Move.Tackle"));
	Eaten.PlayerHPDivisor = 2;
	CheckFirst(Eaten, true);

	// Trick swaps in another item on turn 1 and swaps it back on turn 2.
	FScenario Swapped = MakeRow(TEXT("Item swapped for another"), Unburden, Food, TEXT("Move.Trick"));
	Swapped.Opponent.HeldItem = TEXT("Item.LifeOrb");
	CheckFirst(Swapped, false);

	FScenario Reentered = MakeRow(TEXT("Leaving the field ends the boost"), Unburden, Food, TEXT("Move.KnockOff"));
	Reentered.bPlayerReserve = true;
	Reentered.PlayerSwitchTurn = 1;
	Reentered.PlayerSwitchBackTurn = 2;
	Reentered.Turns = 4;
	CheckFirst(Reentered, false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHarvestTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Harvest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHarvestTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorItemAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const TCHAR* Purpose = TEXT("Rule.Ability.Harvest");
	const auto MakeRow = [Purpose](const TCHAR* Label, const TCHAR* Ability, const TCHAR* Move, const uint32 Draw)
	{
		FScenario Scenario{Label, Move};
		Scenario.OpponentMove = TEXT("Move.Tackle");
		Scenario.Player = {TEXT("Species.Exeggutor"), Ability, 50, 100};
		Scenario.Player.HeldItem = TEXT("Item.SitrusBerry");
		Scenario.PlayerHPDivisor = 2;
		Scenario.Dice.OtherDraws = {{Purpose, Draw}};
		Scenario.bResolveLastEndTurn = true;
		return Scenario;
	};
	const auto CheckItem = [this, &Catalog](const FScenario& Scenario, const FName Item)
	{
		int32 HPAfter = 0;
		Check(*this, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				HPAfter = O.PlayerHPAfter;
				return T.TestEqual(FString::Printf(TEXT("%s: the holder's item"), Scenario.Label), O.PlayerItem, Item);
			});
		return HPAfter;
	};
	const TCHAR* Harvest = TEXT("Ability.Harvest");
	const TCHAR* Harden = TEXT("Move.Harden");
	const TCHAR* Sun = TEXT("Move.SunnyDay");
	CheckItem(MakeRow(TEXT("The draw succeeds"), Harvest, Harden, 0), Sitrus);
	CheckItem(MakeRow(TEXT("The draw fails"), Harvest, Harden, 1), NAME_None);
	CheckItem(MakeRow(TEXT("Chlorophyll regrows nothing"), TEXT("Ability.Chlorophyll"), Harden, 0), NAME_None);
	CheckItem(MakeRow(TEXT("Harsh sunlight needs no draw"), Harvest, Sun, 1), Sitrus);
	FScenario Suppressed = MakeRow(TEXT("Cloud Nine suppresses the sunlight"), Harvest, Sun, 1);
	Suppressed.Opponent = {TEXT("Species.Golduck"), TEXT("Ability.CloudNine"), 50, 50};
	CheckItem(Suppressed, NAME_None);
	FScenario KnockedOff = MakeRow(TEXT("A Berry knocked off is not regrown"), Harvest, Harden, 0);
	KnockedOff.OpponentMove = TEXT("Move.KnockOff");
	KnockedOff.PlayerHPDivisor = 0;
	CheckItem(KnockedOff, NAME_None);

	// Still at half HP or less: the regrown Berry is eaten again at once.
	FScenario Low = MakeRow(TEXT("Low HP without a regrown Berry"), Harvest, Harden, 1);
	Low.PlayerHPDivisor = 6;
	Low.Opponent.Level = 20;
	const int32 HPWithout = CheckItem(Low, NAME_None);
	Low.Label = TEXT("Low HP eats the regrown Berry");
	Low.Dice.OtherDraws = {{Purpose, 0}};
	const int32 HPWith = CheckItem(Low, NAME_None);
	TestTrue(TEXT("The regrown Berry heals at once"), HPWith > HPWithout);
	TestFalse(TEXT("Only Berries regrow"), FBattleAbilityRules::CanHarvestRestore(
		FBattleAbilityRules::GetHarvestId(), false, false, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPickupTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Pickup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPickupTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorItemAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckPickup = [this, &Catalog](const TCHAR* Label, const TCHAR* Ability, const TCHAR* OwnItem,
		const TCHAR* TargetItem, const FName Expected)
	{
		FScenario Scenario{Label, TEXT("Move.Tackle")};
		Scenario.Player = {TEXT("Species.Meowth"), Ability, 50, 100};
		Scenario.Player.HeldItem = OwnItem;
		Scenario.Opponent.HeldItem = TargetItem;
		Scenario.OpponentHPDivisor = 2;
		Scenario.bResolveLastEndTurn = true;
		Check(*this, Catalog, Scenario, [Label, Expected](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString::Printf(TEXT("%s: the holder's item"), Label), O.PlayerItem, Expected)
					&& T.TestTrue(FString::Printf(TEXT("%s: the target's item is gone"), Label), O.TargetItem.IsNone());
			});
	};
	const TCHAR* Berry = TEXT("Item.SitrusBerry");
	CheckPickup(TEXT("The target's eaten Berry"), TEXT("Ability.Pickup"), nullptr, Berry, Sitrus);
	CheckPickup(TEXT("Technician takes nothing"), TEXT("Ability.Technician"), nullptr, Berry, NAME_None);
	CheckPickup(TEXT("The holder already has an item"), TEXT("Ability.Pickup"), TEXT("Item.Leftovers"), Berry, Leftovers);
	CheckPickup(TEXT("A popped Air Balloon"), TEXT("Ability.Pickup"), nullptr, TEXT("Item.AirBalloon"), NAME_None);

	// Earthquake makes all three others eat; the draw picks the third one, the right opponent.
	FSpreadScenario Spread{TEXT("Three eaten Berries"), TEXT("Move.Earthquake")};
	Spread.User = {TEXT("Species.Meowth"), TEXT("Ability.Pickup"), 50, 200};
	Spread.Others.HeldItem = Berry;
	Spread.Others.CurrentHP = 60;
	Spread.OtherDraws = {{TEXT("Rule.Ability.Pickup"), 2}};
	Spread.bResolveLastEndTurn = true;
	CheckSpread(*this, Catalog, Spread, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("The holder gains one Berry"), O.UserItem, Sitrus)
				&& T.TestTrue(TEXT("It comes from the drawn battler"), O.EventLog.Contains(FString::Printf(
					TEXT("%u src=%llu/Item.SitrusBerry"),
					static_cast<uint32>(EBattleEventType::ItemTransferred), OpponentRightBattler)));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorUnnerveTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Unnerve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorUnnerveTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorItemAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const FSide Unnerve = {TEXT("Species.Persian"), TEXT("Ability.Unnerve"), 50, 100};
	const FSide Plain = {TEXT("Species.Persian"), TEXT("Ability.Limber"), 50, 100};
	const auto CheckBerry = [this, &Catalog](const FScenario& Scenario, const FName Item, const int32 Activations)
	{
		Check(*this, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString::Printf(TEXT("%s: the target's item"), Scenario.Label), O.TargetItem, Item)
					&& T.TestEqual(FString::Printf(TEXT("%s: entry activations"), Scenario.Label),
						O.Abilities.CountActivations(PlayerBattler, TEXT("Ability.Unnerve")), Activations);
			});
	};
	FScenario Hit{TEXT("A low target cannot eat"), TEXT("Move.Tackle")};
	Hit.Player = Unnerve;
	Hit.Opponent.HeldItem = TEXT("Item.SitrusBerry");
	Hit.OpponentHPDivisor = 2;
	CheckBerry(Hit, Sitrus, 1);
	FScenario PlainHit = Hit;
	PlainHit.Label = TEXT("A low target eats against Limber");
	PlainHit.Player = Plain;
	CheckBerry(PlainHit, NAME_None, 0);

	FScenario EndTurn = Hit;
	EndTurn.Label = TEXT("The Berry stays uneaten at the end of the turn");
	EndTurn.bResolveLastEndTurn = true;
	CheckBerry(EndTurn, Sitrus, 1);

	FScenario Leaves = Hit;
	Leaves.Label = TEXT("The target eats once the holder leaves");
	Leaves.Turns = 2;
	Leaves.bPlayerReserve = true;
	Leaves.PlayerSwitchTurn = 1;
	CheckBerry(Leaves, NAME_None, 1);

	FScenario Faints = Hit;
	Faints.Label = TEXT("The target eats once the holder faints");
	Faints.Move = TEXT("Move.Explosion");
	Faints.OpponentHPDivisor = 0;
	Faints.bPlayerReserve = true;
	CheckBerry(Faints, NAME_None, 1);

	FScenario Paralyzed = Hit;
	Paralyzed.Label = TEXT("Lum Berry stays uneaten too");
	Paralyzed.Move = TEXT("Move.ThunderWave");
	Paralyzed.Opponent.HeldItem = TEXT("Item.LumBerry");
	Check(*this, Catalog, Paralyzed, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The target stays paralyzed"),
				O.TargetMajorStatus == FBattleMajorStatusRules::GetParalysisId());
		});

	FScenario Balloon = Hit;
	Balloon.Label = TEXT("Items other than Berries still work");
	Balloon.Opponent.HeldItem = TEXT("Item.AirBalloon");
	CheckBerry(Balloon, NAME_None, 1);
	return true;
}

#endif

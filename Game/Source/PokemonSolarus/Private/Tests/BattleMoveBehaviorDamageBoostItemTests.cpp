#if WITH_DEV_AUTOMATION_TESTS

// Item Batch 1 MoveBehavior rows: held items that only raise their holder's damage, Gen VII
// rules (type boosters, Plates, Incenses, Muscle Band, Wise Glasses, Expert Belt). Each case
// compares the holder with the same battler holding nothing. The table's own rules are in
// BattleItemDamageBoostTests.cpp; the harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleItemDamageBoost.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorDamageBoostItemPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	/** Checks the player's damage with Item, in percent of its damage without an item. */
	void CheckBoost(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog, const FString& Label,
		FScenario Scenario, const TCHAR* Item, const int32 MinimumPercent, const int32 MaximumPercent)
	{
		Scenario.Label = *Label;
		Scenario.Dice.DamageRoll = 0;  // The 100% roll, so rounding hides less of the boost.
		const auto Run = [&](const TCHAR* HeldItem)
		{
			int32 Damage = 0;
			Scenario.Player.HeldItem = HeldItem;
			Check(Test, Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
				{
					Damage = O.LastUseDamage;
					return T.TestTrue(Label + TEXT(": the hit lands and leaves the target standing"),
						Damage > 0 && O.TargetHPAfter > 0);
				});
			return Damage;
		};
		const int32 Without = Run(nullptr);
		const int32 With = Run(Item);
		if (!Test.TestTrue(Label, With * 100 >= Without * MinimumPercent && With * 100 <= Without * MaximumPercent))
		{
			Test.AddInfo(FString::Printf(TEXT("%s: %d damage with the item, %d without"), *Label, With, Without));
		}
	}

	FScenario Using(const TCHAR* Move)
	{
		return FScenario{Move, Move};
	}

	/** A plain damaging move of each type that Blastoise is not immune to. */
	const TCHAR* GetMoveOfType(const EPokemonType Type)
	{
		switch (Type)
		{
		case EPokemonType::Normal: return TEXT("Move.Strength");
		case EPokemonType::Fire: return TEXT("Move.Flamethrower");
		case EPokemonType::Water: return TEXT("Move.Surf");
		case EPokemonType::Electric: return TEXT("Move.Thunderbolt");
		case EPokemonType::Grass: return TEXT("Move.SeedBomb");
		case EPokemonType::Ice: return TEXT("Move.IceBeam");
		case EPokemonType::Fighting: return TEXT("Move.AuraSphere");
		case EPokemonType::Poison: return TEXT("Move.SludgeBomb");
		case EPokemonType::Ground: return TEXT("Move.Earthquake");
		case EPokemonType::Flying: return TEXT("Move.DrillPeck");
		case EPokemonType::Psychic: return TEXT("Move.Psychic");
		case EPokemonType::Bug: return TEXT("Move.XScissor");
		case EPokemonType::Rock: return TEXT("Move.PowerGem");
		case EPokemonType::Ghost: return TEXT("Move.ShadowBall");
		case EPokemonType::Dragon: return TEXT("Move.DragonPulse");
		case EPokemonType::Dark: return TEXT("Move.DarkPulse");
		case EPokemonType::Steel: return TEXT("Move.IronHead");
		case EPokemonType::Fairy: return TEXT("Move.Moonblast");
		default: return nullptr;
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTypeBoostItemTest,
	"PokemonSolarus.Battle.MoveBehavior.Item.TypeBoost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTypeBoostItemTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageBoostItemPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	for (const FBattleItemDamageBoost& Boost : FBattleItemDamageBoosts::GetAll())
	{
		const FString Item = Boost.ItemId.GetDefinitionId().GetName().ToString();
		const FBattleItemDefinition* Definition = Catalog.FindItem(Boost.ItemId);
		if (!TestNotNull(Item + TEXT(" is in the production catalog"), Definition)) continue;
		TestTrue(Item + TEXT(" is a held item other moves can take"),
			Definition->Kind == EBattleItemKind::Held && Definition->bCanBeTakenByMove);
		if (Boost.MoveType == EPokemonType::Invalid) continue;
		CheckBoost(*this, Catalog, Item + TEXT(" raises its type 1.2x"),
			Using(GetMoveOfType(Boost.MoveType)), *Item, 115, 125);
		CheckBoost(*this, Catalog, Item + TEXT(" leaves another type alone"),
			Using(Boost.MoveType == EPokemonType::Fire ? TEXT("Move.Surf") : TEXT("Move.Flamethrower")),
			*Item, 100, 100);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorGeneralBoostItemTest,
	"PokemonSolarus.Battle.MoveBehavior.Item.GeneralBoost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorGeneralBoostItemTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageBoostItemPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const TCHAR* MuscleBand = TEXT("Item.MuscleBand");
	const TCHAR* WiseGlasses = TEXT("Item.WiseGlasses");
	const TCHAR* ExpertBelt = TEXT("Item.ExpertBelt");
	const TCHAR* Physical = TEXT("Move.Earthquake");
	const TCHAR* Special = TEXT("Move.IceBeam");
	CheckBoost(*this, Catalog, TEXT("Muscle Band raises physical moves 1.1x"), Using(Physical), MuscleBand, 106, 114);
	CheckBoost(*this, Catalog, TEXT("Muscle Band leaves special moves alone"), Using(Special), MuscleBand, 100, 100);
	CheckBoost(*this, Catalog, TEXT("Wise Glasses raises special moves 1.1x"),
		Using(TEXT("Move.Thunderbolt")), WiseGlasses, 106, 114);
	CheckBoost(*this, Catalog, TEXT("Wise Glasses leaves physical moves alone"), Using(Physical), WiseGlasses, 100, 100);
	CheckBoost(*this, Catalog, TEXT("Expert Belt raises super-effective hits 1.2x"),
		Using(TEXT("Move.Thunderbolt")), ExpertBelt, 117, 123);
	CheckBoost(*this, Catalog, TEXT("Expert Belt leaves neutral hits alone"), Using(Physical), ExpertBelt, 100, 100);
	CheckBoost(*this, Catalog, TEXT("Expert Belt leaves resisted hits alone"), Using(Special), ExpertBelt, 100, 100);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorBoostItemInteractionTest,
	"PokemonSolarus.Battle.MoveBehavior.Item.BoostInteractions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorBoostItemInteractionTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorDamageBoostItemPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Technician judges the move's power before the item: a 60-power move keeps both boosts.
	FScenario Technician = Using(TEXT("Move.Swift"));
	Technician.Player = {TEXT("Species.Persian"), TEXT("Ability.Technician"), 50, 100};
	Technician.PlayerStartStages = {{EBattleStat::SpecialAttack, 2}};
	CheckBoost(*this, Catalog, TEXT("Silk Scarf keeps Technician's boost"), Technician, TEXT("Item.SilkScarf"), 115, 125);

	// The opponent is faster and takes the item before the holder strikes.
	FScenario KnockedOff = Using(TEXT("Move.Flamethrower"));
	KnockedOff.OpponentMove = TEXT("Move.KnockOff");
	KnockedOff.Player = {TEXT("Species.Charizard"), TEXT("Ability.SolarPower"), 50, 100};
	KnockedOff.Opponent.Speed = 200;
	CheckBoost(*this, Catalog, TEXT("A knocked-off Charcoal gives nothing"), KnockedOff, TEXT("Item.Charcoal"), 100, 100);

	// The boost is silent: it neither reveals nor uses up the item.
	FScenario Kept = Using(TEXT("Move.Flamethrower"));
	Kept.Label = TEXT("Charcoal stays held");
	Kept.Player.HeldItem = TEXT("Item.Charcoal");
	Check(*this, Catalog, Kept, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Charcoal stays held"), O.PlayerItem, FName(TEXT("Item.Charcoal")))
				&& T.TestFalse(TEXT("Charcoal stays hidden"), O.Forms.Get(PlayerBattler).HeldItem.bRevealed);
		});
	return true;
}

#endif

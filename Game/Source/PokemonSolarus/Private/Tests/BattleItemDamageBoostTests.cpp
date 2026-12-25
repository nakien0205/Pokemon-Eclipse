#if WITH_DEV_AUTOMATION_TESTS

// Pure rules of the damage-boost item table (BattleItemDamageBoost): which hits each item
// raises, by how much, and where in the formula. Battles are in
// BattleMoveBehaviorDamageBoostItemTests.cpp.

#include "Battle/BattleItem.h"
#include "Battle/BattleItemDamageBoost.h"
#include "BattleTestFactories.h"
#include "Misc/AutomationTest.h"

namespace BattleItemDamageBoostTests
{
	FBattleItemDamageBoostFacts MakeFacts(const EPokemonType Type, const EBattleMoveCategory Category)
	{
		FBattleItemDamageBoostFacts Facts;
		Facts.MoveType = Type;
		Facts.MoveCategory = Category;
		return Facts;
	}

	const FBattleItemDamageBoost* FindBoost(FAutomationTestBase& Test, const TCHAR* Item)
	{
		const FBattleItemDamageBoost* Boost =
			FBattleItemDamageBoosts::Find(BattleTest::MakeDefinitionId<FItemId>(Item));
		Test.TestNotNull(Item, Boost);
		return Boost;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleItemDamageBoostTableTest,
	"PokemonSolarus.Battle.ItemDamageBoost.Table",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleItemDamageBoostTableTest::RunTest(const FString& Parameters)
{
	TSet<EPokemonType> BoostedTypes;
	TSet<FName> Names;
	for (const FBattleItemDamageBoost& Boost : FBattleItemDamageBoosts::GetAll())
	{
		const FName Name = Boost.ItemId.GetDefinitionId().GetName();
		const FString Label = Name.ToString();
		TestFalse(Label + TEXT(" is listed once"), Names.Contains(Name));
		Names.Add(Name);
		TestEqual(Label + TEXT(" is a damage-boost item"),
			FBattleItemRules::GetKind(Boost.ItemId), EBattleHeldItemRuleKind::DamageBoost);
		TestTrue(Label + TEXT(" raises damage"), Boost.ModifierQ12 > 4096);

		TArray<FBattleAbilityItemHookDefinition> Hooks;
		if (TestTrue(Label + TEXT(" builds its hook"),
				FBattleItemRules::TryBuildHookDefinitions(Boost.ItemId, Hooks))
			&& TestEqual(Label + TEXT(" has one hook"), Hooks.Num(), 1))
		{
			TestEqual(Label + TEXT(" uses its table hook point"), Hooks[0].HookPoint, Boost.HookPoint);
			TestEqual(Label + TEXT(" is never revealed by its boost"),
				Hooks[0].RevealPolicy, EBattleAbilityItemRevealPolicy::Never);
		}
		if (Boost.MoveType != EPokemonType::Invalid)
		{
			BoostedTypes.Add(Boost.MoveType);
			TestEqual(Label + TEXT(" raises power 1.2x"), Boost.ModifierQ12, 4915);
		}
	}
	TestEqual(TEXT("Every type has a boosting item"), BoostedTypes.Num(), FBattleTypeChart::TypeCount);
	TestNull(TEXT("Life Orb is not in the table"),
		FBattleItemDamageBoosts::Find(FBattleItemRules::GetLifeOrbId()));
	TestNull(TEXT("No item is not in the table"), FBattleItemDamageBoosts::Find(FItemId()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleItemDamageBoostAppliesTest,
	"PokemonSolarus.Battle.ItemDamageBoost.Applies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleItemDamageBoostAppliesTest::RunTest(const FString& Parameters)
{
	using namespace BattleItemDamageBoostTests;
	using EType = EPokemonType;
	using ECategory = EBattleMoveCategory;
	const FBattleItemDamageBoost* Charcoal = FindBoost(*this, TEXT("Item.Charcoal"));
	const FBattleItemDamageBoost* MuscleBand = FindBoost(*this, TEXT("Item.MuscleBand"));
	const FBattleItemDamageBoost* WiseGlasses = FindBoost(*this, TEXT("Item.WiseGlasses"));
	const FBattleItemDamageBoost* ExpertBelt = FindBoost(*this, TEXT("Item.ExpertBelt"));
	if (Charcoal == nullptr || MuscleBand == nullptr || WiseGlasses == nullptr || ExpertBelt == nullptr)
	{
		return false;
	}
	const auto Applies = [](const FBattleItemDamageBoost* Boost, const FBattleItemDamageBoostFacts& Facts)
	{
		return FBattleItemDamageBoosts::Applies(*Boost, Facts);
	};
	const FBattleItemDamageBoostFacts FireSpecial = MakeFacts(EType::Fire, ECategory::Special);
	const FBattleItemDamageBoostFacts FirePhysical = MakeFacts(EType::Fire, ECategory::Physical);
	const FBattleItemDamageBoostFacts Struggle = MakeFacts(EType::Invalid, ECategory::Physical);

	TestTrue(TEXT("Charcoal raises special Fire moves"), Applies(Charcoal, FireSpecial));
	TestTrue(TEXT("Charcoal raises physical Fire moves"), Applies(Charcoal, FirePhysical));
	TestFalse(TEXT("Charcoal leaves Water alone"),
		Applies(Charcoal, MakeFacts(EType::Water, ECategory::Special)));
	TestFalse(TEXT("Charcoal leaves Struggle alone"), Applies(Charcoal, Struggle));
	TestFalse(TEXT("Charcoal leaves status moves alone"),
		Applies(Charcoal, MakeFacts(EType::Fire, ECategory::Status)));

	TestEqual(TEXT("Muscle Band is 1.1x"), MuscleBand->ModifierQ12, 4505);
	TestTrue(TEXT("Muscle Band raises physical moves"), Applies(MuscleBand, FirePhysical));
	TestTrue(TEXT("Muscle Band raises Struggle"), Applies(MuscleBand, Struggle));
	TestFalse(TEXT("Muscle Band leaves special moves alone"), Applies(MuscleBand, FireSpecial));
	TestEqual(TEXT("Wise Glasses is 1.1x"), WiseGlasses->ModifierQ12, 4505);
	TestTrue(TEXT("Wise Glasses raises special moves"), Applies(WiseGlasses, FireSpecial));
	TestFalse(TEXT("Wise Glasses leaves physical moves alone"), Applies(WiseGlasses, FirePhysical));

	TestEqual(TEXT("Expert Belt is 1.2x"), ExpertBelt->ModifierQ12, 4915);
	FBattleItemDamageBoostFacts Hit = FireSpecial;
	TestFalse(TEXT("Expert Belt leaves neutral hits alone"), Applies(ExpertBelt, Hit));
	Hit.TypeEffectiveness = {1, 2};
	TestFalse(TEXT("Expert Belt leaves resisted hits alone"), Applies(ExpertBelt, Hit));
	Hit.TypeEffectiveness = {2, 1};
	TestTrue(TEXT("Expert Belt raises 2x hits"), Applies(ExpertBelt, Hit));
	Hit.TypeEffectiveness = {4, 1};
	TestTrue(TEXT("Expert Belt raises 4x hits"), Applies(ExpertBelt, Hit));

	Hit.bSuppressed = true;
	TestFalse(TEXT("A suppressed Charcoal does nothing"), Applies(Charcoal, Hit));
	TestFalse(TEXT("A suppressed Expert Belt does nothing"), Applies(ExpertBelt, Hit));
	return true;
}

#endif

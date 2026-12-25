#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for Ancient Power, Silver Wind, and Ominous Wind: one 10% roll raises
// all five of the user's stats or none of them (Gen VII).

#include "Misc/AutomationTest.h"
#include "BattleMoveBehaviorScenarioTestSupport.h"

namespace BattleMoveBehaviorSharedChancePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Moves[] = {TEXT("Move.AncientPower"), TEXT("Move.SilverWind"), TEXT("Move.OminousWind")};

	/** The user's Attack, Defense, Sp. Atk, Sp. Def, Speed, accuracy, and evasion stages. */
	TArray<int32> ReadStages(const FBattleStatStages& Stages)
	{
		TArray<int32> Values;
		for (const EBattleStat Stat : {EBattleStat::Attack, EBattleStat::Defense, EBattleStat::SpecialAttack,
			EBattleStat::SpecialDefense, EBattleStat::Speed, EBattleStat::Accuracy, EBattleStat::Evasion})
		{
			Values.Add(Stage(Stages, Stat));
		}
		return Values;
	}

	/** A user whose move deals damage and rolls the given secondary draw (0-99). */
	FScenario MakeRoll(const TCHAR* Move, const uint32 Draw)
	{
		FScenario Scenario{Move, Move};
		Scenario.Player = {TEXT("Species.Chansey"), TEXT("Ability.NaturalCure"), 50, 100};
		Scenario.Dice.Secondary = Draw;
		return Scenario;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSharedChanceRollTest,
	"PokemonSolarus.Battle.MoveBehavior.SharedChance.Roll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSharedChanceRollTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSharedChancePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	const auto CheckRoll = [this, &Fixture](
		const FScenario& Scenario, const TArray<int32>& Stages, const int32 Draws)
	{
		Check(*this, Fixture.Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("The move hits"), O.TargetDamageDealt > 0)
					&& T.TestEqual(TEXT("All stats rise, or none"), ReadStages(O.PlayerStages), Stages)
					&& T.TestEqual(TEXT("Secondary draws"), O.SecondaryDraws, Draws);
			});
	};
	const TArray<int32> Raised{1, 1, 1, 1, 1, 0, 0};
	const TArray<int32> Unchanged{0, 0, 0, 0, 0, 0, 0};
	for (const TCHAR* Move : Moves)
	{
		CheckRoll(MakeRoll(Move, 9), Raised, 1);
		CheckRoll(MakeRoll(Move, 10), Unchanged, 1);
	}

	// A failed roll followed by rolls that would pass: a second draw would raise the later stats.
	FScenario NoReroll = MakeRoll(TEXT("Move.AncientPower"), 0);
	NoReroll.Label = TEXT("Later stats do not roll again");
	NoReroll.Dice.SecondaryDraws = {99, 0};
	CheckRoll(NoReroll, Unchanged, 1);

	// Attack cannot rise, so the next stat makes the group's one roll.
	FScenario Capped = MakeRoll(TEXT("Move.AncientPower"), 9);
	Capped.Label = TEXT("A capped first stat does not stop the others");
	Capped.PlayerStartStages = {{EBattleStat::Attack, 6}};
	CheckRoll(Capped, {6, 1, 1, 1, 1, 0, 0}, 1);
	Capped.Label = TEXT("A capped first stat and a failed roll");
	Capped.Dice.SecondaryDraws = {10, 0};
	CheckRoll(Capped, {6, 0, 0, 0, 0, 0, 0}, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSharedChanceAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.SharedChance.AbilitiesAndSubstitute",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSharedChanceAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSharedChancePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const TArray<int32> Raised{1, 1, 1, 1, 1, 0, 0};
	const TArray<int32> Unchanged{0, 0, 0, 0, 0, 0, 0};

	for (const TCHAR* Move : Moves)
	{
		// Serene Grace doubles the one roll's chance to 20%.
		for (const uint32 Draw : {19u, 20u})
		{
			FScenario SereneGrace = MakeRoll(Move, Draw);
			SereneGrace.Player.Ability = TEXT("Ability.SereneGrace");
			Check(*this, Catalog, SereneGrace, [&](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(TEXT("Serene Grace raises all stats below 20 only"),
							ReadStages(O.PlayerStages), Draw < 20 ? Raised : Unchanged)
						&& T.TestEqual(TEXT("Serene Grace keeps one draw"), O.SecondaryDraws, 1);
				});
		}

		FScenario SheerForce = MakeRoll(Move, 0);
		SheerForce.Player = {TEXT("Species.Nidoking"), TEXT("Ability.SheerForce"), 50, 100};
		FOutcome Plain;
		FOutcome Boosted;
		FString Error;
		FScenario WithoutSheerForce = SheerForce;
		WithoutSheerForce.Player.Ability = TEXT("Ability.PoisonPoint");
		if (!TestTrue(TEXT("Both runs finish"), TryRun(Catalog, SheerForce, Boosted, Error)
				&& TryRun(Catalog, WithoutSheerForce, Plain, Error)))
		{
			AddError(Error);
			return false;
		}
		TestEqual(TEXT("Sheer Force removes every boost"), ReadStages(Boosted.PlayerStages), Unchanged);
		TestEqual(TEXT("Sheer Force never rolls"), Boosted.SecondaryDraws, 0);
		TestTrue(TEXT("Sheer Force raises the damage"), Boosted.TargetDamageDealt > Plain.TargetDamageDealt);
		TestEqual(TEXT("Without it the stats rise"), ReadStages(Plain.PlayerStages), Raised);

		// The boosts are the user's own, so the target's Substitute does not stop them.
		for (const uint32 Draw : {9u, 10u})
		{
			FScenario Substitute = MakeRoll(Move, Draw);
			Substitute.OpponentMove = TEXT("Move.Substitute");
			Substitute.Opponent.Speed = 200;
			Check(*this, Catalog, Substitute, [&](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(TEXT("The target only paid for its Substitute"),
							O.TargetHPLost, O.TargetMaxHP / 4)
						&& T.TestTrue(TEXT("The Substitute took the hit"), O.TargetDamageDealt > 0)
						&& T.TestEqual(TEXT("All stats rise behind a Substitute, or none"),
							ReadStages(O.PlayerStages), Draw < 10 ? Raised : Unchanged)
						&& T.TestEqual(TEXT("One draw"), O.SecondaryDraws, 1);
				});
		}
	}

	FScenario Immune = MakeRoll(TEXT("Move.OminousWind"), 0);
	Immune.Label = TEXT("Ominous Wind against a Normal type");
	Immune.Opponent = Bulky;
	Check(*this, Catalog, Immune, [&](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The target is immune"), O.bImmune)
				&& T.TestEqual(TEXT("No stat rises"), ReadStages(O.PlayerStages), Unchanged)
				&& T.TestEqual(TEXT("No draw"), O.SecondaryDraws, 0);
		});
	return true;
}

#endif

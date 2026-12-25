#if WITH_DEV_AUTOMATION_TESTS

// Batch 23b MoveBehavior rows, Gen VII rules: Clear Smog never misses and returns its target's stat
// stages to 0. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorClearSmogPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const FocusEnergy = TEXT("Move.FocusEnergy");
	const EBattleStat AllStats[] = {EBattleStat::Attack, EBattleStat::Defense, EBattleStat::SpecialAttack,
		EBattleStat::SpecialDefense, EBattleStat::Speed, EBattleStat::Accuracy, EBattleStat::Evasion};

	/** Every stage of both sides starts raised or lowered; the opponent's own move changes none. */
	FScenario MakeSmog(const TCHAR* Label)
	{
		FScenario S{Label, TEXT("Move.ClearSmog")};
		S.OpponentMove = FocusEnergy;
		int32 Change = 2;
		for (const EBattleStat Stat : AllStats)
		{
			S.OpponentStartStages.Add({Stat, Change});
			S.PlayerStartStages.Add({Stat, Change});
			Change = -Change;
		}
		return S;
	}

	bool AreAllNeutral(const FBattleStatStages& Stages)
	{
		for (const EBattleStat Stat : AllStats)
		{
			if (Stage(Stages, Stat) != 0) return false;
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorClearSmogTest,
	"PokemonSolarus.Battle.MoveBehavior.ClearSmog.StageReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorClearSmogTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorClearSmogPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto ExpectReset = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The hit deals damage"), O.LastUseDamage > 0)
			&& T.TestTrue(TEXT("Every stage of the target is 0"), AreAllNeutral(O.TargetStages))
			&& T.TestEqual(TEXT("One reset event"), O.StageResetEvents, 1)
			&& T.TestEqual(TEXT("No stage change event"), O.StageChangeEvents, 0)
			&& T.TestEqual(TEXT("The user's stages stay"), Stage(O.PlayerStages, EBattleStat::Attack), 2);
	};
	const auto ExpectKept = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Attack stays raised"), Stage(O.TargetStages, EBattleStat::Attack), 2)
			&& T.TestEqual(TEXT("Defense stays lowered"), Stage(O.TargetStages, EBattleStat::Defense), -2)
			&& T.TestEqual(TEXT("No reset event"), O.StageResetEvents, 0);
	};

	Check(*this, Catalog, MakeSmog(TEXT("Clear Smog")), ExpectReset);
	FScenario Evasive = MakeSmog(TEXT("It never misses"));
	Evasive.OpponentStartStages = {{EBattleStat::Evasion, 6}};
	Evasive.Dice.Accuracy = 99;
	Check(*this, Catalog, Evasive, ExpectReset);
	const FSide Holders[] = {
		{TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 50},
		{TEXT("Species.Primeape"), TEXT("Ability.Defiant"), 50, 50}};
	for (const FSide& Side : Holders)
	{
		const TCHAR* Ability = Side.Ability;
		FScenario Holder = MakeSmog(Ability);
		Holder.Opponent = Side;
		Check(*this, Catalog, Holder, [&ExpectReset, Ability](FAutomationTestBase& T, const FOutcome& O)
			{
				return ExpectReset(T, O) && T.TestEqual(TEXT("The Ability stays silent"),
					O.Abilities.CountActivations(OpponentBattler, Ability), 0);
			});
	}
	FScenario Focused = MakeSmog(TEXT("Focus Energy stays"));
	Focused.Opponent.Speed = 200;
	Focused.OpponentStartStages = {{EBattleStat::Attack, 2}};
	Check(*this, Catalog, Focused, [&ExpectReset](FAutomationTestBase& T, const FOutcome& O)
		{
			return ExpectReset(T, O) && T.TestTrue(TEXT("The target still focuses"),
				O.TargetVolatiles.ContainsByPredicate([](const FConditionId& Id)
					{ return Id.GetDefinitionId().GetName() == FName(TEXT("Condition.FocusEnergy")); }));
		});

	FScenario Substitute = MakeSmog(TEXT("Through a Substitute"));
	Substitute.OpponentMove = TEXT("Move.Substitute");
	Substitute.Opponent.Speed = 400;
	Check(*this, Catalog, Substitute, ExpectKept);
	FScenario Steel = MakeSmog(TEXT("Steel is immune"));
	Steel.Opponent = {TEXT("Species.Magneton"), TEXT("Ability.Sturdy"), 50, 50};
	Check(*this, Catalog, Steel, [&ExpectKept](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Immune"), O.bImmune) && ExpectKept(T, O); });
	return true;
}

#endif

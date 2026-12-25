#if WITH_DEV_AUTOMATION_TESTS

// Batch 23a MoveBehavior rows, Gen VII rules: Flame Burst also takes 1/16 of its maximum HP from the
// target's ally. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorSplashDamagePrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const FlameBurst = TEXT("Move.FlameBurst");
	inline const FSide Neighbor = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};

	/** Flame Burst at the left opponent; the right one stands next to it. */
	FSpreadScenario MakeBurst(const TCHAR* Label)
	{
		FSpreadScenario S{Label, FlameBurst};
		S.OpponentRight = Neighbor;
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFlameBurstTest,
	"PokemonSolarus.Battle.MoveBehavior.SplashDamage.FlameBurst",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFlameBurstTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSplashDamagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	Check(*this, Catalog, FScenario{TEXT("A single battle"), FlameBurst}, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The target is hit"), O.TargetHPLost > 0)
				&& T.TestEqual(TEXT("One hit"), O.DamageEvents, 1)
				&& T.TestEqual(TEXT("No failure without a neighbor"), O.PlayerMoveFailures, 0);
		});

	// Expected HP the neighbor loses: 1/16 for the splash, plus 1/4 when it made a Substitute.
	struct FCase
	{
		FSpreadScenario Scenario;
		bool bSplashes = true;
		bool bNeighborPaidSubstitute = false;
		bool bTargetHit = true;
	};
	TArray<FCase> Cases;
	Cases.Add({MakeBurst(TEXT("The target's ally"))});
	{
		FCase& Case = Cases.Add_GetRef({MakeBurst(TEXT("An ally behind a Substitute"))});
		Case.Scenario.Actions = {{OpponentRightBattler, TEXT("Move.Substitute"), 300}};
		Case.bNeighborPaidSubstitute = true;
	}
	{
		FCase& Case = Cases.Add_GetRef({MakeBurst(TEXT("An ally using Protect"))});
		Case.Scenario.Actions = {{OpponentRightBattler, TEXT("Move.Protect"), 300}};
	}
	{
		FCase& Case = Cases.Add_GetRef({MakeBurst(TEXT("An ally with Magic Guard"))});
		Case.Scenario.OpponentRight = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 50};
		Case.bSplashes = false;
	}
	{
		FCase& Case = Cases.Add_GetRef({MakeBurst(TEXT("The target faints"))});
		Case.Scenario.Others.CurrentHP = 1;
	}
	{
		FCase& Case = Cases.Add_GetRef({MakeBurst(TEXT("The target's Substitute takes the hit"))});
		Case.Scenario.Actions = {{OpponentBattler, TEXT("Move.Substitute"), 300}};
	}
	{
		FCase& Case = Cases.Add_GetRef({MakeBurst(TEXT("The target uses Protect"))});
		Case.Scenario.Actions = {{OpponentBattler, TEXT("Move.Protect"), 300}};
		Case.bSplashes = false;
		Case.bTargetHit = false;
	}
	{
		FCase& Case = Cases.Add_GetRef({MakeBurst(TEXT("The target has Flash Fire"))});
		Case.Scenario.Others = {TEXT("Species.Ninetales"), TEXT("Ability.FlashFire"), 50, 50};
		Case.bSplashes = false;
		Case.bTargetHit = false;
	}
	for (const FCase& Case : Cases)
	{
		CheckSpread(*this, Catalog, Case.Scenario, [&Case](FAutomationTestBase& T, const FSpreadOutcome& O)
			{
				const int32 MaxHP = O.OpponentRight.MaxHP;
				return T.TestEqual(TEXT("HP the neighbor lost"), O.OpponentRight.HPLost,
						(Case.bSplashes ? MaxHP / 16 : 0) + (Case.bNeighborPaidSubstitute ? MaxHP / 4 : 0))
					&& T.TestEqual(TEXT("The target was hit"), O.OpponentLeft.HPLost > 0, Case.bTargetHit)
					&& T.TestEqual(TEXT("The user's own ally is not splashed"), O.Ally.HPLost, 0);
			});
	}

	FSpreadScenario Fainting = MakeBurst(TEXT("The splash knocks the ally out"));
	Fainting.OpponentRight = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50, 5};
	return CheckSpread(*this, Catalog, Fainting, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("The neighbor's last HP"), O.OpponentRight.HPLost, 5)
				&& T.TestEqual(TEXT("The neighbor fainted"),
					O.Forms.Get(OpponentRightBattler).CurrentHP, 0);
		});
}

#endif

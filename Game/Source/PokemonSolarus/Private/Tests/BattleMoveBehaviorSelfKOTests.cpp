#if WITH_DEV_AUTOMATION_TESTS

// Batch 18a MoveBehavior rows: Self-Destruct and Explosion (UserFaintsOnUse) faint the
// user once the move reaches effect execution (Gen VII), even when it misses or the
// target is protected or immune, but not when the user never acts (flinch). A self-KO
// that also takes the opponent's last Pokemon is a simultaneous faint, which the player
// loses. In a Double battle Explosion hits the ally and both opponents. The harness is
// BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSelfKOTest,
	"PokemonSolarus.Battle.MoveBehavior.SelfKO",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSelfKOTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Hit{TEXT("Self-Destruct hits"), TEXT("Move.SelfDestruct")};
	Hit.Opponent = Bulky;
	Check(*this, Catalog, Hit, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Self-Destruct damages the target once"), O.DamageEvents, 1)
				&& T.TestTrue(TEXT("The target survives"), O.TargetHPAfter > 0)
				&& T.TestEqual(TEXT("The user faints"), O.PlayerHPAfter, 0)
				&& T.TestEqual(TEXT("The player's last Pokemon fainted: defeat"),
					O.BattleOutcome, EBattleOutcome::Defeat)
				&& T.TestEqual(TEXT("An ordinary defeat"), O.OutcomeCause, EBattleOutcomeCause::Ordinary);
		});
	FScenario Explosion{TEXT("Explosion hits harder"), TEXT("Move.Explosion")};
	Explosion.Opponent = Bulky;
	FOutcome SelfDestructOutcome;
	FString Error;
	if (!TryRun(Catalog, Hit, SelfDestructOutcome, Error))
	{
		AddError(Error);
		return false;
	}
	Check(*this, Catalog, Explosion, [&SelfDestructOutcome](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Power 250 outdamages power 200"),
					O.TargetHPLost > SelfDestructOutcome.TargetHPLost)
				&& T.TestEqual(TEXT("The user faints"), O.PlayerHPAfter, 0);
		});

	FScenario Missed{TEXT("Self-Destruct misses"), TEXT("Move.SelfDestruct")};
	Missed.Opponent = Bulky;
	// Evasion +6 cuts accuracy 100 to 33, so the forced draw of 99 misses.
	Missed.OpponentStartStages = {{EBattleStat::Evasion, 6}};
	Missed.Dice.Accuracy = 99;
	Check(*this, Catalog, Missed, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The move misses"), O.bMissed)
				&& T.TestEqual(TEXT("The target takes no damage"), O.TargetHPLost, 0)
				&& T.TestEqual(TEXT("The user still faints"), O.PlayerHPAfter, 0);
		});
	FScenario Immune{TEXT("Explosion into a Ghost"), TEXT("Move.Explosion")};
	Immune.Opponent = Ghost;
	Check(*this, Catalog, Immune, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The Ghost is immune"), O.bImmune)
				&& T.TestEqual(TEXT("The Ghost takes no damage"), O.TargetHPLost, 0)
				&& T.TestEqual(TEXT("The user still faints"), O.PlayerHPAfter, 0);
		});
	FScenario Protected{TEXT("Explosion into Protect"), TEXT("Move.Explosion")};
	Protected.Opponent = Bulky;
	Protected.OpponentMove = TEXT("Move.Protect");
	Check(*this, Catalog, Protected, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Protect blocks the damage"), O.TargetHPLost, 0)
				&& T.TestEqual(TEXT("The user still faints"), O.PlayerHPAfter, 0);
		});

	// A user that never acts keeps its HP: the faster opponent's Bite flinches it.
	FScenario Flinched{TEXT("Self-Destruct after a flinch"), TEXT("Move.SelfDestruct")};
	Flinched.Player.Speed = 40;
	Flinched.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
	Flinched.OpponentMove = TEXT("Move.Bite");
	Check(*this, Catalog, Flinched, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Self-Destruct deals no damage"), O.TargetHPLost, 0)
				&& T.TestTrue(TEXT("The flinched user does not faint"), O.PlayerHPAfter > 0)
				&& T.TestEqual(TEXT("The battle continues"), O.BattleOutcome, EBattleOutcome::InProgress);
		});

	FScenario BothFaint{TEXT("Explosion takes the opponent's last Pokemon"), TEXT("Move.Explosion")};
	BothFaint.Opponent = Bulky;
	BothFaint.Opponent.CurrentHP = 1;
	Check(*this, Catalog, BothFaint, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The target faints"), O.TargetHPAfter, 0)
				&& T.TestEqual(TEXT("The user faints"), O.PlayerHPAfter, 0)
				&& T.TestEqual(TEXT("A simultaneous faint is a defeat"),
					O.BattleOutcome, EBattleOutcome::Defeat)
				&& T.TestEqual(TEXT("The cause is the simultaneous faint"),
					O.OutcomeCause, EBattleOutcomeCause::SimultaneousFaint);
		});
	FScenario Benched{TEXT("Explosion with an opponent reserve"), TEXT("Move.Explosion")};
	Benched.Opponent = Bulky;
	Benched.Opponent.CurrentHP = 1;
	Benched.bOpponentReserve = true;
	Check(*this, Catalog, Benched, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Both active Pokemon faint"), O.TargetHPAfter + O.PlayerHPAfter, 0)
				&& T.TestEqual(TEXT("The opponent still has a Pokemon: ordinary defeat"),
					O.OutcomeCause, EBattleOutcomeCause::Ordinary);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSelfKOSpreadTest,
	"PokemonSolarus.Battle.MoveBehavior.SelfKOSpread",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSelfKOSpreadTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	const FSpreadScenario Explosion{TEXT("Explosion in a Double battle"), TEXT("Move.Explosion")};
	CheckSpread(*this, Fixture.Catalog, Explosion, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			bool bOk = T.TestEqual(TEXT("Explosion hits all three other battlers"), O.FirstTurnDamageEvents, 3);
			for (const uint64 Value : OtherBattlers)
			{
				bOk &= T.TestTrue(TEXT("Every other battler loses HP"),
					O.For(Value).HPLost > 0);
			}
			return bOk && T.TestEqual(TEXT("The user faints"), O.UserHPAfter, 0);
		});
	return true;
}

#endif

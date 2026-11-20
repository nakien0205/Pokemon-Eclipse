#if WITH_DEV_AUTOMATION_TESTS

// Batch 16 MoveBehavior rows: moves whose effect lands on the target through descriptors
// the runtime already executes but no earlier move used (Block's Trap, Feint's
// BreaksProtection, Heal Pulse's Heal on the target, Swagger and Flatter's raise then
// confusion, Dragon Tail and Circle Throw's Switch after the hit), plus Petal Blizzard's
// all-adjacent spread damage. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTrapAndProtectionBreakTest,
	"PokemonSolarus.Battle.MoveBehavior.TrapAndProtectionBreak",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTrapAndProtectionBreakTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Block always hits and traps: the target, which has a reserve, cannot choose Switch
	// next turn. Protect does not stop it.
	FScenario Block{TEXT("Block roll 99"), TEXT("Move.Block")};
	Block.Dice.Accuracy = 99;
	Block.bOpponentReserve = true;
	Block.bReadTargetSwitchLegality = true;
	Check(*this, Catalog, Block, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestFalse(TEXT("Block leaves the target no Switch"), O.bTargetCanSwitchNextTurn); });
	FScenario Free{TEXT("No Block"), TEXT("Move.Harden")};
	Free.bOpponentReserve = true;
	Free.bReadTargetSwitchLegality = true;
	Check(*this, Catalog, Free, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Control: an untrapped target with a reserve may switch"), O.bTargetCanSwitchNextTurn); });
	FScenario Guarded{TEXT("Block vs Protect"), TEXT("Move.Block"), TEXT("Move.Protect")};
	Guarded.bOpponentReserve = true;
	Guarded.bReadTargetSwitchLegality = true;
	Check(*this, Catalog, Guarded, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestFalse(TEXT("Protect does not stop Block"), O.bTargetCanSwitchNextTurn); });

	// Feint hits through Protect (it lifts it); the same Protect blocks Tackle.
	FScenario Feint{TEXT("Feint vs Protect"), TEXT("Move.Feint"), TEXT("Move.Protect")};
	Check(*this, Catalog, Feint, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Feint hits a protected target"), O.DamageEvents, 1)
				&& T.TestTrue(TEXT("Feint deals damage"), O.TargetHPLost > 0);
		});
	FScenario Blocked{TEXT("Tackle vs Protect"), TEXT("Move.Tackle"), TEXT("Move.Protect")};
	Check(*this, Catalog, Blocked, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Control: Protect blocks Tackle"), O.DamageEvents, 0); });
	FScenario Quick{TEXT("Feint priority"), TEXT("Move.Feint"), TEXT("Move.Tackle")};
	Quick.Player.Speed = 10;
	Check(*this, Catalog, Quick, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Feint (+2) moves before a faster target"), O.bPlayerMovedFirst)
				&& T.TestEqual(TEXT("Feint hits an unprotected target"), O.DamageEvents, 1);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHealAndConfusingBoostTest,
	"PokemonSolarus.Battle.MoveBehavior.HealAndConfusingBoosts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHealAndConfusingBoostTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Heal Pulse always hits and heals the target by half its maximum HP, rounded half up.
	static constexpr int32 StartHP = 20;
	FScenario Heal{TEXT("Heal Pulse roll 99"), TEXT("Move.HealPulse")};
	Heal.Opponent.CurrentHP = StartHP;
	Heal.Dice.Accuracy = 99;
	Check(*this, Catalog, Heal, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Heal Pulse restores half the target's maximum HP"),
				O.TargetHPAfter, FMath::Min(O.TargetMaxHP, StartHP + (O.TargetMaxHP + 1) / 2));
		});
	FScenario HealGuarded{TEXT("Heal Pulse vs Protect"), TEXT("Move.HealPulse"), TEXT("Move.Protect")};
	HealGuarded.Opponent.CurrentHP = StartHP;
	Check(*this, Catalog, HealGuarded, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Protect blocks Heal Pulse"), O.TargetHPAfter, StartHP); });

	// Swagger and Flatter raise the target's stat, then confuse it; in Gen VII the
	// confusion still lands when the stat is already +6. A miss does neither.
	struct FBoost { const TCHAR* Move; EBattleStat Stat; int32 Delta; uint32 MissRoll; };
	for (const FBoost Boost : {FBoost{TEXT("Move.Swagger"), EBattleStat::Attack, 2, 85},
		FBoost{TEXT("Move.Flatter"), EBattleStat::SpecialAttack, 1, 100}})
	{
		FScenario Raise{Boost.Move, Boost.Move, TEXT("Move.Tackle")};
		Check(*this, Catalog, Raise, [Boost](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Boost.Move) + TEXT(": raises the target's stat"),
						Stage(O.TargetStages, Boost.Stat), Boost.Delta)
					&& T.TestTrue(FString(Boost.Move) + TEXT(": confuses the target"), O.bTargetConfused);
			});
		FScenario Capped{TEXT("at +6"), Boost.Move, TEXT("Move.Tackle")};
		Capped.OpponentStartStages = {{Boost.Stat, 6}};
		Check(*this, Catalog, Capped, [Boost](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Boost.Move) + TEXT(" at +6: the stat stays at +6"),
						Stage(O.TargetStages, Boost.Stat), 6)
					&& T.TestTrue(FString(Boost.Move) + TEXT(" at +6: still confuses"), O.bTargetConfused);
			});
		if (Boost.MissRoll < 100)
		{
			FScenario Miss{TEXT("miss"), Boost.Move, TEXT("Move.Tackle")};
			Miss.Dice.Accuracy = Boost.MissRoll;
			Check(*this, Catalog, Miss, [Boost](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestTrue(FString(Boost.Move) + TEXT(": misses on its accuracy roll"), O.bMissed)
						&& T.TestEqual(FString(Boost.Move) + TEXT(": a miss raises nothing"),
							Stage(O.TargetStages, Boost.Stat), 0)
						&& T.TestFalse(FString(Boost.Move) + TEXT(": a miss does not confuse"), O.bTargetConfused);
				});
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorForcedSwitchAndAllAdjacentTest,
	"PokemonSolarus.Battle.MoveBehavior.ForcedSwitchAndAllAdjacent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorForcedSwitchAndAllAdjacentTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Dragon Tail and Circle Throw: priority -6, hit, then force the target out when it has
	// a reserve. Without one the hit still lands; a miss or Protect stops both.
	for (const TCHAR* Move : {TEXT("Move.DragonTail"), TEXT("Move.CircleThrow")})
	{
		FScenario Drag{Move, Move};
		Drag.bOpponentReserve = true;
		Check(*this, Catalog, Drag, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(FString(Move) + TEXT(": moves after a slower target"), O.bPlayerMovedFirst)
					&& T.TestEqual(FString(Move) + TEXT(": the hit lands"), O.DamageEvents, 1)
					&& T.TestEqual(FString(Move) + TEXT(": forces one switch"), O.SwitchEvents, 1);
			});
		FScenario Alone{TEXT("no reserve"), Move};
		Check(*this, Catalog, Alone, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Move) + TEXT(" without a reserve: the hit lands"), O.DamageEvents, 1)
					&& T.TestEqual(FString(Move) + TEXT(" without a reserve: no switch"), O.SwitchEvents, 0);
			});
		FScenario Miss{TEXT("miss"), Move};
		Miss.bOpponentReserve = true;
		Miss.Dice.Accuracy = 90;
		Check(*this, Catalog, Miss, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(FString(Move) + TEXT(": accuracy 90 misses on roll 90"), O.bMissed)
					&& T.TestEqual(FString(Move) + TEXT(": a miss forces no switch"), O.SwitchEvents, 0);
			});
		FScenario Guarded{TEXT("vs Protect"), Move, TEXT("Move.Protect")};
		Guarded.bOpponentReserve = true;
		Check(*this, Catalog, Guarded, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Move) + TEXT(": Protect blocks the hit"), O.DamageEvents, 0)
					&& T.TestEqual(FString(Move) + TEXT(": Protect blocks the switch"), O.SwitchEvents, 0);
			});
	}

	// Double battle: Petal Blizzard hits the ally and both opponents.
	FSpreadScenario Petal{TEXT("Petal Blizzard in a Double battle"), TEXT("Move.PetalBlizzard")};
	CheckSpread(*this, Catalog, Petal, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Petal Blizzard hits the ally"), O.Ally.DamageEvents, 1)
				&& T.TestEqual(TEXT("Petal Blizzard hits the left opponent"), O.OpponentLeft.DamageEvents, 1)
				&& T.TestEqual(TEXT("Petal Blizzard hits the right opponent"), O.OpponentRight.DamageEvents, 1);
		});
	return true;
}

#endif

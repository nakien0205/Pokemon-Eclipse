#if WITH_DEV_AUTOMATION_TESTS

// Batch 24a MoveBehavior rows, Gen VII rules: Jump Kick and High Jump Kick cost the user half of its
// maximum HP when they hit nobody.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorCrashDamagePrivate
{
	using namespace BattleMoveBehaviorPowerPrivate;

	const TCHAR* const JumpKick = TEXT("Move.JumpKick");
	const TCHAR* const HighJumpKick = TEXT("Move.HighJumpKick");
	/** Hitmonlee at level 50 has 125 HP, so a crash costs 62. */
	inline const FSide Kicker = {TEXT("Species.Hitmonlee"), TEXT("Ability.Limber"), 50, 100};
	constexpr int32 KickerCrash = 62;

	/** The user acts first against a target that never touches its HP. */
	FScenario MakeKick(const TCHAR* Label, const TCHAR* Move = JumpKick)
	{
		FScenario S{Label, Move};
		S.Player = Kicker;
		S.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 100, 50};
		S.OpponentMove = TEXT("Move.SwordsDance");
		return S;
	}

	int32 LostHP(const FOutcome& O)
	{
		return O.PlayerHPBefore - O.PlayerHPAfter;
	}

	bool ExpectCrash(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Nothing is hit"), O.DamageEvents, 0)
			&& T.TestEqual(TEXT("Half of the maximum HP, rounded down"), LostHP(O), KickerCrash);
	}

	bool ExpectNoCrash(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("The user keeps its HP"), LostHP(O), 0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorCrashDamageCausesTest,
	"PokemonSolarus.Battle.MoveBehavior.CrashDamage.Causes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorCrashDamageCausesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorCrashDamagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	for (const TCHAR* Move : {JumpKick, HighJumpKick})
	{
		FScenario Miss = MakeKick(TEXT("A miss"), Move);
		Miss.Dice.Accuracy = 99;
		Check(*this, Catalog, Miss, [](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestTrue(TEXT("Missed"), O.bMissed) && ExpectCrash(T, O); });
	}
	FScenario Protect = MakeKick(TEXT("Into Protect"));
	Protect.OpponentMove = TEXT("Move.Protect");
	Check(*this, Catalog, Protect, ExpectCrash);
	FScenario Immune = MakeKick(TEXT("Into a Ghost"));
	Immune.Opponent = Ghost;
	Check(*this, Catalog, Immune, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Immune"), O.bImmune) && ExpectCrash(T, O); });
	FScenario Airborne = MakeKick(TEXT("Into a target in the air"));
	Airborne.OpponentMove = TEXT("Move.Fly");
	Airborne.Opponent.Speed = 200;
	Check(*this, Catalog, Airborne, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Out of reach"), O.bUnreachable) && ExpectCrash(T, O); });

	Check(*this, Catalog, MakeKick(TEXT("A hit")), [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("It hits"), O.DamageEvents, 1) && ExpectNoCrash(T, O); });
	FScenario Shielded = MakeKick(TEXT("Into a Substitute"));
	Shielded.OpponentMove = TEXT("Move.Substitute");
	Shielded.Opponent.Speed = 200;
	Check(*this, Catalog, Shielded, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("It hits"), O.DamageEvents, 1) && ExpectNoCrash(T, O); });
	// The target knocks itself out first with a move that cannot touch a Ghost.
	FScenario Gone = MakeKick(TEXT("Without a target"));
	Gone.Player = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 100};
	Gone.OpponentMove = TEXT("Move.Explosion");
	Gone.Opponent.Speed = 200;
	Gone.bOpponentReserve = true;
	Check(*this, Catalog, Gone, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("The target fainted"), O.TargetHPAfter, 0) && ExpectNoCrash(T, O); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorCrashDamageUserTest,
	"PokemonSolarus.Battle.MoveBehavior.CrashDamage.User",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorCrashDamageUserTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorCrashDamagePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const auto MakeMiss = [](const TCHAR* Label)
	{
		FScenario S = MakeKick(Label);
		S.Dice.Accuracy = 99;
		return S;
	};

	FScenario Survives = MakeMiss(TEXT("63 HP left"));
	Survives.Player.CurrentHP = KickerCrash + 1;
	Check(*this, Catalog, Survives, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("1 HP remains"), O.PlayerHPAfter, 1); });
	FScenario Faints = MakeMiss(TEXT("62 HP left"));
	Faints.Player.CurrentHP = KickerCrash;
	Check(*this, Catalog, Faints, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The user faints"), O.PlayerHPAfter, 0)
				&& T.TestTrue(TEXT("The battle is over"), O.BattleOutcome != EBattleOutcome::InProgress);
		});

	FScenario MagicGuard = MakeMiss(TEXT("Magic Guard"));
	MagicGuard.Player = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 100};
	Check(*this, Catalog, MagicGuard, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Missed"), O.bMissed) && ExpectNoCrash(T, O); });
	FScenario RockHead = MakeMiss(TEXT("Rock Head"));
	RockHead.Player = {TEXT("Species.Golem"), TEXT("Ability.RockHead"), 50, 100};
	Check(*this, Catalog, RockHead, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Rock Head does not help"), LostHP(O), O.PlayerMaxHP / 2); });
	FScenario Berry = MakeMiss(TEXT("Sitrus Berry"));
	Berry.Player.CurrentHP = 100;
	Berry.Player.HeldItem = TEXT("Item.SitrusBerry");
	Check(*this, Catalog, Berry, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("The Berry is eaten"), O.bPlayerHoldsItem)
				&& T.TestTrue(TEXT("It heals after the crash"), O.PlayerHPAfter > 100 - KickerCrash);
		});
	return CheckPowers(*this, {
		{TEXT("no ability"), JumpKick, 100, [](FScenario& S) { S.Player = Kicker; }},
		{TEXT("Reckless"), JumpKick, 120, [](FScenario& S)
			{
				S.Player = Kicker;
				S.Player.Ability = TEXT("Ability.Reckless");
			}},
		{TEXT("Reckless"), HighJumpKick, 156, [](FScenario& S)
			{
				S.Player = Kicker;
				S.Player.Ability = TEXT("Ability.Reckless");
			}}});
}

#endif

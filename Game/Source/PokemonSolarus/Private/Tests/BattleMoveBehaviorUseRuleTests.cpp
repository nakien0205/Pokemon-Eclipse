#if WITH_DEV_AUTOMATION_TESTS

// Batch 24a MoveBehavior rows, Gen VII rules: Fake Out works only as the user's first action on the
// field, and Sucker Punch only against a target that is about to attack.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorUseRulePrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const FakeOut = TEXT("Move.FakeOut");
	const TCHAR* const SuckerPunch = TEXT("Move.SuckerPunch");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");
	const TCHAR* const Tackle = TEXT("Move.Tackle");

	/** A sturdy user against a target that is faster, so only priority lets the user act first. */
	FScenario MakeStrike(const TCHAR* Label, const TCHAR* Move, const TCHAR* TargetMove, const int32 Turns = 1)
	{
		FScenario S{Label, Move};
		S.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
		S.Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
		S.OpponentMove = TargetMove;
		S.Turns = Turns;
		return S;
	}

	bool ExpectHit(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("It hits"), O.DamageEvents, 1)
			&& T.TestEqual(TEXT("It never fails"), O.PlayerMoveFailures, 0);
	}

	bool ExpectFailure(FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No damage"), O.DamageEvents, 0)
			&& T.TestEqual(TEXT("It fails once"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("PP is spent"), O.PlayerMovePPSpent, 1);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorUseRuleFakeOutTest,
	"PokemonSolarus.Battle.MoveBehavior.UseRule.FakeOut",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorUseRuleFakeOutTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorUseRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	Check(*this, Catalog, MakeStrike(TEXT("First turn"), FakeOut, SwordsDance),
		[](FAutomationTestBase& T, const FOutcome& O)
		{ return ExpectHit(T, O) && T.TestTrue(TEXT("The target flinches"), O.bTargetFlinched); });
	Check(*this, Catalog, MakeStrike(TEXT("Two turns"), FakeOut, SwordsDance, 2),
		[](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Only the first use hits"), O.DamageEventsByTurn == TArray<int32>({1, 0}))
				&& T.TestEqual(TEXT("The second use fails"), O.PlayerMoveFailures, 1)
				&& T.TestTrue(TEXT("The target acts on turn 2"), O.bTargetUsedMoveLastTurn)
				&& T.TestEqual(TEXT("Both uses spend PP"), O.PlayerMovePPSpent, 2);
		});
	FScenario Back = MakeStrike(TEXT("Back after a switch"), FakeOut, SwordsDance, 4);
	Back.bPlayerReserve = true;
	Back.PlayerSwitchTurn = 1;
	Back.PlayerSwitchBackTurn = 2;
	Check(*this, Catalog, Back, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("It hits again"), O.DamageEventsByTurn == TArray<int32>({1, 0, 0, 1}))
				&& T.TestEqual(TEXT("It never fails"), O.PlayerMoveFailures, 0);
		});
	FScenario Asleep = MakeStrike(TEXT("After a sleeping turn"), FakeOut, SwordsDance, 5);
	Asleep.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	Check(*this, Catalog, Asleep, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Asleep on turn 1"), O.PlayerUsedMoveByTurn[0])
				&& T.TestEqual(TEXT("It never hits"), O.DamageEvents, 0)
				&& T.TestTrue(TEXT("It fails once awake"), O.PlayerMoveFailures > 0);
		});
	FScenario Bag = MakeStrike(TEXT("After a Bag turn"), FakeOut, SwordsDance, 2);
	Bag.PlayerBagTurn = 0;
	Check(*this, Catalog, Bag, ExpectFailure);

	const auto HitsWithoutFlinch = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return ExpectHit(T, O) && T.TestFalse(TEXT("No flinch"), O.bTargetFlinched);
	};
	FScenario Focused = MakeStrike(TEXT("Into Inner Focus"), FakeOut, SwordsDance);
	Focused.Opponent = InnerFocus;
	Check(*this, Catalog, Focused, HitsWithoutFlinch);
	FScenario Dusty = MakeStrike(TEXT("Into Shield Dust"), FakeOut, SwordsDance);
	Dusty.Opponent = {TEXT("Species.Caterpie"), TEXT("Ability.ShieldDust"), 100, 50};
	Check(*this, Catalog, Dusty, HitsWithoutFlinch);

	// The target sets up while the user is off the field.
	const auto MakeReturn = [](const TCHAR* Label, const TCHAR* SetUp)
	{
		FScenario S = MakeStrike(Label, FakeOut, SetUp, 3);
		S.OpponentTurnMoves = {SetUp, SwordsDance};
		S.bPlayerReserve = true;
		S.PlayerSwitchTurn = 0;
		S.PlayerSwitchBackTurn = 1;
		return S;
	};
	Check(*this, Catalog, MakeReturn(TEXT("Into a Substitute"), TEXT("Move.Substitute")), HitsWithoutFlinch);
	Check(*this, Catalog, MakeReturn(TEXT("Under Psychic Terrain"), TEXT("Move.PsychicTerrain")),
		[](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("It is used"), O.PlayerUsedMoveByTurn[2])
				&& T.TestEqual(TEXT("Priority is blocked"), O.DamageEvents, 0)
				&& T.TestFalse(TEXT("No flinch"), O.bTargetFlinched);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorUseRuleSuckerPunchTest,
	"PokemonSolarus.Battle.MoveBehavior.UseRule.SuckerPunch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorUseRuleSuckerPunchTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorUseRulePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	Check(*this, Catalog, MakeStrike(TEXT("Against an attack"), SuckerPunch, Tackle), ExpectHit);
	Check(*this, Catalog, MakeStrike(TEXT("Against a charging turn"), SuckerPunch, TEXT("Move.SolarBeam")), ExpectHit);
	Check(*this, Catalog, MakeStrike(TEXT("Against a status move"), SuckerPunch, SwordsDance), ExpectFailure);
	Check(*this, Catalog, MakeStrike(TEXT("After a faster priority attack"), SuckerPunch, TEXT("Move.QuickAttack")),
		ExpectFailure);
	Check(*this, Catalog, MakeStrike(TEXT("Into Protect"), SuckerPunch, TEXT("Move.Protect")), ExpectFailure);
	FScenario Switch = MakeStrike(TEXT("Against a switch"), SuckerPunch, Tackle);
	Switch.bOpponentReserve = true;
	Switch.OpponentReserveMove = Tackle;
	Switch.OpponentSwitchTurn = 0;
	Check(*this, Catalog, Switch, ExpectFailure);
	FScenario Bag = MakeStrike(TEXT("Against a Bag action"), SuckerPunch, Tackle);
	Bag.OpponentBagTurn = 0;
	Check(*this, Catalog, Bag, ExpectFailure);
	Check(*this, Catalog, MakeStrike(TEXT("Against a recharging target"), SuckerPunch, TEXT("Move.HyperBeam"), 2),
		[](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Only the first use hits"), O.DamageEventsByTurn == TArray<int32>({1, 0}))
				&& T.TestEqual(TEXT("The second use fails"), O.PlayerMoveFailures, 1);
		});
	// Taunt leaves the target with nothing but Struggle.
	FScenario Struggle = MakeStrike(TEXT("Against Struggle"), SuckerPunch, SwordsDance, 2);
	Struggle.PlayerFirstTurnMove = TEXT("Move.Taunt");
	Struggle.OpponentTurnMoves = {SwordsDance, TEXT("Move.BuiltIn.Struggle")};
	Check(*this, Catalog, Struggle, [](FAutomationTestBase& T, const FOutcome& O)
		{ return ExpectHit(T, O) && T.TestTrue(TEXT("The target struggles"), O.bTargetUsedMoveLastTurn); });

	FSpreadScenario Redirected{TEXT("Drawn to a target that already acted"), SuckerPunch};
	Redirected.Actions = {{OpponentBattler, Tackle, 50}, {OpponentRightBattler, TEXT("Move.FollowMe"), 50}};
	CheckSpread(*this, Catalog, Redirected, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("It fails"), O.UserMoveFailures, 1)
				&& T.TestEqual(TEXT("The chosen target is not hit"), O.OpponentLeft.DamageEvents, 0)
				&& T.TestEqual(TEXT("Neither is the other"), O.OpponentRight.DamageEvents, 0);
		});
	return true;
}

#endif

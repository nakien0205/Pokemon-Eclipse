#if WITH_DEV_AUTOMATION_TESTS

// Batch 24b MoveBehavior rows, Gen VII rules: Rollout locks the user in for five turns while it
// hits and doubles its power each time; Defense Curl doubles all of it.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "../Battle/BattleRollout.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorRolloutPrivate
{
	using namespace BattleMoveBehaviorPowerPrivate;
	using FArrange = TFunction<void(FScenario&)>;

	const TCHAR* const Rollout = TEXT("Move.Rollout");
	const TCHAR* const DefenseCurl = TEXT("Move.DefenseCurl");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");

	/** So weak that a whole row leaves the target standing. */
	inline const FSide WeakUser = {TEXT("Species.Chansey"), TEXT("Ability.NaturalCure"), 50, 100};

	FArrange Turns(const int32 Count, FArrange Arrange = [](FScenario&) {})
	{
		return [Count, Arrange](FScenario& S)
		{
			S.Turns = Count;
			S.Player = WeakUser;
			Arrange(S);
		};
	}

	bool IsLocked(const FOutcome& O)
	{
		return O.PlayerVolatiles.Contains(FBattleRolloutRules::GetConditionId());
	}

	FScenario MakeRow(const TCHAR* Label, const int32 Count)
	{
		FScenario S{Label, Rollout, SwordsDance};
		S.Player = WeakUser;
		S.Turns = Count;
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRolloutPowerTest,
	"PokemonSolarus.Battle.MoveBehavior.Rollout.Power",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRolloutPowerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRolloutPrivate;
	const auto Curl = [](FScenario& S) { S.PlayerFirstTurnMove = DefenseCurl; };
	return CheckPowers(*this, {
		{TEXT("turn 1"), Rollout, 30, Turns(1)},
		{TEXT("turn 2"), Rollout, 60, Turns(2)},
		{TEXT("turn 3"), Rollout, 120, Turns(3)},
		{TEXT("turn 4"), Rollout, 240, Turns(4)},
		{TEXT("turn 5"), Rollout, 480, Turns(5)},
		{TEXT("turn 6 starts over"), Rollout, 30, Turns(6)},
		{TEXT("after a miss"), Rollout, 30, Turns(3, [](FScenario& S) { S.Dice.AccuracyDraws = {0, 99, 0}; })},
		{TEXT("after Protect"), Rollout, 30, Turns(3, [](FScenario& S)
			{ S.OpponentTurnMoves = {SwordsDance, TEXT("Move.Protect"), SwordsDance}; })},
		{TEXT("after a turn asleep"), Rollout, 30, Turns(3, [](FScenario& S)
			{ S.OpponentTurnMoves = {TEXT("Move.Hypnosis"), SwordsDance}; })},
		{TEXT("after Defense Curl"), Rollout, 60, Turns(2, Curl)},
		{TEXT("after Defense Curl, second hit"), Rollout, 120, Turns(3, Curl)},
		{TEXT("after Defense Curl at maximum Defense"), Rollout, 60, Turns(2, [Curl](FScenario& S)
			{
				Curl(S);
				S.PlayerStartStages = {{EBattleStat::Defense, 6}};
			})},
		{TEXT("Defense Curl ends with a switch"), Rollout, 30, Turns(4, [Curl](FScenario& S)
			{
				Curl(S);
				S.bPlayerReserve = true;
				S.PlayerSwitchTurn = 1;
				S.PlayerSwitchBackTurn = 2;
			})}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRolloutLockTest,
	"PokemonSolarus.Battle.MoveBehavior.Rollout.Lock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRolloutLockTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRolloutPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Menu = MakeRow(TEXT("The lock closes the menu"), 1);
	Menu.PlayerSpareMove = TEXT("Move.Tackle");
	Menu.bPlayerReserve = true;
	Menu.bReadPlayerNextTurn = true;
	Check(*this, Catalog, Menu, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The first hit starts the lock"), IsLocked(O))
				&& T.TestEqual(TEXT("Only one move is legal"), O.PlayerNextLegalMoves.Num(), 1)
				&& T.TestEqual(TEXT("Only Fight is legal"),
					O.PlayerNextLegalKinds, TArray<EBattleActionKind>{EBattleActionKind::Fight})
				// Tackle, the benched Snorlax, and the Switch, Bag, and Run commands.
				&& T.TestEqual(TEXT("Every other option is locked"), O.PlayerNextRampageLockedOptions, 5);
		});

	FScenario LastPP = MakeRow(TEXT("Five turns on one PP"), 5);
	LastPP.PlayerMoveStartPP = 1;
	Check(*this, Catalog, LastPP, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("It hits on every turn"), O.DamageEventsByTurn == TArray<int32>({1, 1, 1, 1, 1}))
				&& T.TestEqual(TEXT("One PP is spent"), O.PlayerMovePPSpent, 1)
				&& T.TestFalse(TEXT("The fifth hit ends the lock"), IsLocked(O))
				&& T.TestFalse(TEXT("The user is not confused"), O.bPlayerConfused);
		});
	FScenario Pressured = MakeRow(TEXT("Into Pressure"), 3);
	Pressured.Opponent = {TEXT("Species.Mewtwo"), TEXT("Ability.Pressure"), 50, 50};
	Check(*this, Catalog, Pressured, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Pressure costs one more PP once"), O.PlayerMovePPSpent, 2); });
	FScenario Missed = MakeRow(TEXT("A first use that misses"), 1);
	Missed.Dice.Accuracy = 99;
	Check(*this, Catalog, Missed, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("It misses"), O.bMissed) && T.TestFalse(TEXT("No lock starts"), IsLocked(O)); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRolloutTargetTest,
	"PokemonSolarus.Battle.MoveBehavior.Rollout.DoubleTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRolloutTargetTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FActiveSlotId Left = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
	const FActiveSlotId Right = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Right);

	FSpreadScenario Kept{TEXT("The target is kept"), TEXT("Move.Rollout")};
	Kept.UserTarget = EBattlePosition::Right;
	Kept.Turns = 2;
	CheckSpread(*this, Catalog, Kept, [Right](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestTrue(TEXT("Only the same slot is legal"), O.UserLegalTargets == TArray<FActiveSlotId>({Right}))
				&& T.TestEqual(TEXT("It is hit twice"), O.OpponentRight.DamageEvents, 2)
				&& T.TestEqual(TEXT("The other is never hit"), O.OpponentLeft.DamageEvents, 0);
		});
	FSpreadScenario Fallen = Kept;
	Fallen.Label = TEXT("The target fainted");
	Fallen.OpponentRight = Fallen.Others;
	Fallen.OpponentRight->CurrentHP = 1;
	CheckSpread(*this, Catalog, Fallen, [Left](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestTrue(TEXT("The other opponent becomes legal"), O.UserLegalTargets.Contains(Left))
				&& T.TestEqual(TEXT("It is hit on turn 2"), O.OpponentLeft.DamageEvents, 1);
		});
	return true;
}

#endif

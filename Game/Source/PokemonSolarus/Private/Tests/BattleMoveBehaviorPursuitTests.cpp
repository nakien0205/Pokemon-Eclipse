#if WITH_DEV_AUTOMATION_TESTS

// Batch 24b MoveBehavior rows, Gen VII rules: Pursuit strikes an opponent that chose to switch
// before it leaves, at double power and without missing.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Algo/Count.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorPursuitPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Pursuit = TEXT("Move.Pursuit");

	/** Makes the opponent switch out on the first turn. */
	void OpponentLeaves(FScenario& S)
	{
		S.bOpponentReserve = true;
		S.OpponentSwitchTurn = 0;
	}

	FScenario MakeChase(const TCHAR* Label)
	{
		FScenario S{Label, Pursuit};
		S.Player = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 100};
		OpponentLeaves(S);
		return S;
	}

	int32 CountActions(const TArray<uint64>& Started, const uint64 Battler)
	{
		return Algo::Count(Started, Battler);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPursuitPowerTest,
	"PokemonSolarus.Battle.MoveBehavior.Pursuit.Power",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPursuitPowerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPursuitPrivate;
	return BattleMoveBehaviorPowerPrivate::CheckPowers(*this, {
		{TEXT("against an attack"), Pursuit, 40, [](FScenario& S) { S.OpponentMove = TEXT("Move.Tackle"); }},
		{TEXT("a faster user against a switch"), Pursuit, 80, OpponentLeaves},
		{TEXT("a slower user against a switch"), Pursuit, 80, [](FScenario& S)
			{
				OpponentLeaves(S);
				S.Opponent.Speed = 200;
			}},
		{TEXT("cannot miss a switch"), Pursuit, 80, [](FScenario& S)
			{
				OpponentLeaves(S);
				S.PlayerStartStages = {{EBattleStat::Accuracy, -6}};
				S.Dice.Accuracy = 99;
			}}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPursuitSingleTest,
	"PokemonSolarus.Battle.MoveBehavior.Pursuit.Single",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPursuitSingleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPursuitPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	Check(*this, Catalog, MakeChase(TEXT("One strike, then the switch")), [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The user acts first"),
					O.StartedActions == TArray<uint64>({PlayerBattler, OpponentBattler}))
				&& T.TestEqual(TEXT("It hits once"), O.DamageEvents, 1)
				&& T.TestEqual(TEXT("The switch still happens"), O.SwitchEvents, 1)
				&& T.TestEqual(TEXT("PP is spent once"), O.PlayerMovePPSpent, 1);
		});
	FScenario Fallen = MakeChase(TEXT("The strike knocks the switcher out"));
	Fallen.Opponent.CurrentHP = 1;
	Fallen.Turns = 2;
	Check(*this, Catalog, Fallen, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The switcher faints"), O.TargetHPAfter, 0)
				&& T.TestEqual(TEXT("The user acts on both turns"), CountActions(O.StartedActions, PlayerBattler), 2)
				&& T.TestTrue(TEXT("Its replacement plays turn 2"),
					O.StartedActions.Contains(OpponentReserveBattler));
		});
	FScenario Asleep = MakeChase(TEXT("A sleeping user"));
	Asleep.PlayerStatus = FBattleMajorStatusRules::GetSleepId();
	Check(*this, Catalog, Asleep, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("No damage"), O.DamageEvents, 0)
				&& T.TestEqual(TEXT("The switch goes through"), O.SwitchEvents, 1);
		});

	FScenario Player{TEXT("The player switches"), TEXT("Move.Tackle"), Pursuit};
	Player.bPlayerReserve = true;
	Player.PlayerSwitchTurn = 0;
	Check(*this, Catalog, Player, [](FAutomationTestBase& T, const FOutcome& O)
		{
			const FBattleBattlerState& Leaving = O.Forms.Get(PlayerBattler);
			const FBattleBattlerState& Entering = O.Forms.Get(PlayerReserveBattler);
			return T.TestTrue(TEXT("The opponent acts first"),
					O.StartedActions == TArray<uint64>({OpponentBattler, PlayerBattler}))
				&& T.TestTrue(TEXT("The leaving battler is hit"), Leaving.CurrentHP < Leaving.PermanentStats.MaxHP)
				&& T.TestEqual(TEXT("The entering battler is not"),
					Entering.CurrentHP, Entering.PermanentStats.MaxHP);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPursuitDoubleTest,
	"PokemonSolarus.Battle.MoveBehavior.Pursuit.Double",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPursuitDoubleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPursuitPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const auto MakeDouble = [](const TCHAR* Label, const EBattlePosition Target, const TArray<FSpreadAction>& Actions)
	{
		FSpreadScenario S{Label, Pursuit};
		S.bReserves = true;
		S.UserTarget = Target;
		S.Actions = Actions;
		return S;
	};
	const auto Leaves = [](const uint64 Battler, const int32 Speed)
	{
		return FSpreadAction{Battler, TEXT("Move.Harden"), Speed, EBattlePosition::Left, true};
	};

	CheckSpread(*this, Catalog, MakeDouble(TEXT("Another target was chosen"), EBattlePosition::Right,
			{Leaves(OpponentBattler, 50)}), [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("The switching battler is hit"), O.OpponentLeft.DamageEvents, 1)
				&& T.TestEqual(TEXT("The chosen one is not"), O.OpponentRight.DamageEvents, 0)
				&& T.TestEqual(TEXT("The user acts once"), CountActions(O.StartedActions, PlayerBattler), 1);
		});
	CheckSpread(*this, Catalog, MakeDouble(TEXT("Both opponents switch"), EBattlePosition::Left,
			{Leaves(OpponentBattler, 50), Leaves(OpponentRightBattler, 60)}),
		[](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("The first to leave is hit"), O.OpponentRight.DamageEvents, 1)
				&& T.TestEqual(TEXT("The second is not"), O.OpponentLeft.DamageEvents, 0);
		});
	CheckSpread(*this, Catalog, MakeDouble(TEXT("The ally switches"), EBattlePosition::Left,
			{Leaves(AllyBattler, 50)}), [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("The ally leaves first"), O.StartedActions[0], AllyBattler)
				&& T.TestEqual(TEXT("The ally is not hit"), O.Ally.HPLost, 0)
				&& T.TestEqual(TEXT("The chosen target is hit"), O.OpponentLeft.DamageEvents, 1);
		});
	CheckSpread(*this, Catalog, MakeDouble(TEXT("Two users"), EBattlePosition::Right,
			{{AllyBattler, Pursuit, 90, EBattlePosition::Right}, Leaves(OpponentBattler, 50)}),
		[](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestTrue(TEXT("Both strike before the switch"), O.StartedActions.Num() == 4
					&& O.StartedActions[0] == PlayerBattler && O.StartedActions[1] == AllyBattler
					&& O.StartedActions[2] == OpponentBattler)
				&& T.TestTrue(TEXT("Both hit the switching battler"),
					O.OpponentLeft.HPLost > O.OpponentLeft.DamageDealt)
				&& T.TestEqual(TEXT("The chosen one is not hit"), O.OpponentRight.HPLost, 0);
		});
	return true;
}

#endif

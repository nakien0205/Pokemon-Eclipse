#if WITH_DEV_AUTOMATION_TESTS

// Batch 24a MoveBehavior rows, Gen VII rules: Fury Cutter doubles for each turn in a row it hits.

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorConsecutiveHitPrivate
{
	using namespace BattleMoveBehaviorPowerPrivate;
	using FArrange = TFunction<void(FScenario&)>;

	const TCHAR* const FuryCutter = TEXT("Move.FuryCutter");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");

	/** Weak enough that four hits leave the target standing. */
	inline const FSide WeakUser = {TEXT("Species.Clefable"), TEXT("Ability.MagicGuard"), 50, 100};

	/** Plays the turns with Fury Cutter on each of them unless Arrange scripts another move. */
	FArrange Turns(const int32 Count, FArrange Arrange = [](FScenario&) {})
	{
		return [Count, Arrange](FScenario& S)
		{
			S.Turns = Count;
			S.Player = WeakUser;
			Arrange(S);
		};
	}

	/** The target answers with these moves, one per turn. */
	FArrange TargetUses(TArray<const TCHAR*> Moves)
	{
		return [Moves](FScenario& S) { S.OpponentTurnMoves = Moves; };
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorConsecutiveHitFuryCutterTest,
	"PokemonSolarus.Battle.MoveBehavior.ConsecutiveHit.FuryCutter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorConsecutiveHitFuryCutterTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorConsecutiveHitPrivate;
	const FSide Technician = {TEXT("Species.Persian"), TEXT("Ability.Technician"), 50, 100};
	return CheckPowers(*this, {
		{TEXT("first use"), FuryCutter, 40, Turns(1)},
		{TEXT("second use in a row"), FuryCutter, 80, Turns(2)},
		{TEXT("third use in a row"), FuryCutter, 160, Turns(3)},
		{TEXT("fourth use in a row"), FuryCutter, 160, Turns(4)},
		{TEXT("after a miss"), FuryCutter, 40, Turns(3, [](FScenario& S) { S.Dice.AccuracyDraws = {0, 99, 0}; })},
		{TEXT("after Protect"), FuryCutter, 40,
			Turns(3, TargetUses({SwordsDance, TEXT("Move.Protect"), SwordsDance}))},
		{TEXT("after another move"), FuryCutter, 40, Turns(3, [](FScenario& S)
			{
				S.PlayerFirstTurnMove = TEXT("Move.FocusEnergy");
				S.PlayerTurnMoves = {FuryCutter, TEXT("Move.FocusEnergy"), FuryCutter};
				S.Dice.Critical = 1;
			})},
		{TEXT("after a turn asleep"), FuryCutter, 40, Turns(3, TargetUses({TEXT("Move.Hypnosis"), SwordsDance}))},
		{TEXT("after leaving the field"), FuryCutter, 40, Turns(4, [](FScenario& S)
			{
				S.bPlayerReserve = true;
				S.PlayerSwitchTurn = 1;
				S.PlayerSwitchBackTurn = 2;
			})},
		{TEXT("hits on a Substitute count"), FuryCutter, 160, Turns(3, [](FScenario& S)
			{
				S.Opponent.Speed = 200;
				S.OpponentTurnMoves = {TEXT("Move.Substitute"), SwordsDance};
			})},
		{TEXT("Technician raises the first use"), FuryCutter, 60, [Technician](FScenario& S) { S.Player = Technician; }},
		{TEXT("Technician leaves the second use alone"), FuryCutter, 80, [Technician](FScenario& S)
			{
				S.Player = Technician;
				S.Turns = 2;
			}}});
}

#endif

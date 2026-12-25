#if WITH_DEV_AUTOMATION_TESTS

// Where Pursuit lands in the locked queue, over every mix of up to four actions.

#include "Battle/BattleActionQueue.h"
#include "BattleTestFactories.h"
#include "BattleTestRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleSwitchInterceptionTestsPrivate
{
	using namespace BattleTest;

	enum class EKind : uint8 { Move, Pursuit, Switch, Bag, Count };

	constexpr uint64 Battlers[] = {11, 12, 21, 22};

	FActiveSlotId SlotOf(const int32 Index)
	{
		return MakeActiveSlotId(Index < 2 ? EBattleSide::Player : EBattleSide::Opponent,
			Index % 2 == 0 ? EBattlePosition::Left : EBattlePosition::Right);
	}

	/** Battler Index acts at a Speed of its own, so no tie is drawn. Moves aim at the left opponent. */
	FBattleActionOrderCandidate MakeCandidate(const int32 Index, const EKind Kind)
	{
		const FTrainerId Trainer = MakeNumericId<FTrainerId>(Index < 2 ? 1 : 2);
		const FBattlerId Battler = MakeNumericId<FBattlerId>(Battlers[Index]);
		FBattleActionOrderCandidate Candidate;
		Candidate.ActionId = MakeNumericId<FActionId>(100 + Index);
		Candidate.OrderKey.ActingSlotId = SlotOf(Index);
		Candidate.OrderKey.EffectiveSpeed = 40 + 10 * Index;
		bool bCreated = false;
		switch (Kind)
		{
		case EKind::Switch:
			Candidate.OrderKey.CommandBand = EBattleActionCommandBand::VoluntarySwitch;
			bCreated = FBattleDecision::TryCreateSwitch(
				1, EBattleDecisionRequestKind::Action, Trainer, Battler, MakePartySlotId(2 + Index % 2),
				SlotOf(Index), Candidate.Decision);
			break;
		case EKind::Bag:
			Candidate.OrderKey.CommandBand = EBattleActionCommandBand::Bag;
			bCreated = FBattleDecision::TryCreateBag(1, Trainer, Battler,
				MakeDefinitionId<FItemId>(TEXT("Item.Potion")), MakePartySlotId(0), FActiveSlotId(), Candidate.Decision);
			break;
		default:
			Candidate.OrderKey.CommandBand = EBattleActionCommandBand::Move;
			Candidate.TargetClass = EBattleTargetClass::SelectedOpponent;
			Candidate.bInterceptsSwitch = Kind == EKind::Pursuit;
			Candidate.SelectedTargetBattlerId = MakeNumericId<FBattlerId>(Index < 2 ? Battlers[2] : Battlers[0]);
			bCreated = FBattleDecision::TryCreateFight(1, Trainer, Battler,
				MakeDefinitionId<FMoveId>(TEXT("Move.Any")), SlotOf(Index < 2 ? 2 : 0), Candidate.Decision);
			break;
		}
		check(bCreated);
		return Candidate;
	}

	bool TryLock(const TArray<FBattleActionOrderCandidate>& Candidates, TArray<FBattleLockedAction>& OutQueue)
	{
		FBattleActionQueueLockSpec Spec;
		Spec.BattleId = MakeNumericId<FBattleId>(1);
		Spec.TurnId = MakeNumericId<FTurnId>(1);
		Spec.ResolutionId = MakeNumericId<FResolutionId>(1);
		Spec.Candidates = Candidates;
		// No draw is scripted, so any draw fails the lock.
		FSequenceBattleRandom Random{TArray<uint32>()};
		EBattleActionQueueError Error = EBattleActionQueueError::None;
		return FBattleActionQueueResolver::TryLock(Spec, Random, OutQueue, Error);
	}

	int32 IndexOfBattler(const TArray<FBattleLockedAction>& Queue, const uint64 Battler)
	{
		return Queue.IndexOfByPredicate([Battler](const FBattleLockedAction& Action)
			{ return Action.Decision.GetActingBattlerId() == MakeNumericId<FBattlerId>(Battler); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSwitchInterceptionQueueTest,
	"PokemonSolarus.Battle.SwitchInterception.EveryQueueShape",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleSwitchInterceptionQueueTest::RunTest(const FString& Parameters)
{
	using namespace BattleSwitchInterceptionTestsPrivate;
	constexpr int32 KindCount = static_cast<int32>(EKind::Count);
	int32 Shapes = 0;
	// Each battler takes one of the four kinds or stays out of the queue.
	for (int32 Code = 0; Code < 5 * 5 * 5 * 5; ++Code)
	{
		TArray<FBattleActionOrderCandidate> Marked;
		TArray<FBattleActionOrderCandidate> Plain;
		TArray<int32> Kinds;
		for (int32 Index = 0, Rest = Code; Index < 4; ++Index, Rest /= 5)
		{
			Kinds.Add(Rest % 5);
			if (Rest % 5 < KindCount)
			{
				Marked.Add(MakeCandidate(Index, static_cast<EKind>(Rest % 5)));
				Plain.Add(Marked.Last());
				Plain.Last().bInterceptsSwitch = false;
			}
		}
		if (Marked.IsEmpty())
		{
			continue;
		}
		++Shapes;
		const FString Name = FString::Printf(TEXT("shape %d%d%d%d"), Kinds[0], Kinds[1], Kinds[2], Kinds[3]);
		TArray<FBattleLockedAction> Queue;
		TArray<FBattleLockedAction> Sorted;
		if (!TestTrue(*(Name + TEXT(" locks without a draw")), TryLock(Marked, Queue) && TryLock(Plain, Sorted))
			|| !TestEqual(*(Name + TEXT(" keeps every action")), Queue.Num(), Sorted.Num()))
		{
			return false;
		}

		// The expected order: the sorted queue with each pursuer taken out and put back in front of
		// the first opposing switch.
		TArray<uint64> Expected;
		TArray<uint64> Moved;
		const auto KindOf = [&Kinds](const uint64 Battler)
		{
			for (int32 Index = 0; Index < 4; ++Index)
			{
				if (Battlers[Index] == Battler) return static_cast<EKind>(Kinds[Index]);
			}
			return EKind::Count;
		};
		const auto FirstOpposingSwitch = [&Sorted, &KindOf](const uint64 Battler) -> uint64
		{
			for (const FBattleLockedAction& Action : Sorted)
			{
				const uint64 Other = Action.Decision.GetActingBattlerId().GetValue();
				if (KindOf(Other) == EKind::Switch && (Other < 20) != (Battler < 20)) return Other;
			}
			return 0;
		};
		for (const FBattleLockedAction& Action : Sorted)
		{
			const uint64 Battler = Action.Decision.GetActingBattlerId().GetValue();
			if (KindOf(Battler) == EKind::Switch)
			{
				for (const FBattleLockedAction& Chaser : Sorted)
				{
					const uint64 ChaserId = Chaser.Decision.GetActingBattlerId().GetValue();
					if (KindOf(ChaserId) == EKind::Pursuit && FirstOpposingSwitch(ChaserId) == Battler)
					{
						Expected.Add(ChaserId);
						Moved.Add(ChaserId);
					}
				}
			}
			if (KindOf(Battler) != EKind::Pursuit || FirstOpposingSwitch(Battler) == 0)
			{
				Expected.Add(Battler);
			}
		}
		for (int32 Index = 0; Index < Queue.Num(); ++Index)
		{
			const FBattleLockedAction& Action = Queue[Index];
			const uint64 Battler = Action.Decision.GetActingBattlerId().GetValue();
			TestEqual(*(Name + TEXT(" order")), Battler, Expected[Index]);
			TestEqual(*(Name + TEXT(" ordinal")), Action.QueueOrdinal, static_cast<uint64>(Index + 1));
			const FBattleLockedAction& Before = Sorted[IndexOfBattler(Sorted, Battler)];
			if (Moved.Contains(Battler))
			{
				const uint64 Switcher = FirstOpposingSwitch(Battler);
				TestEqual(*(Name + TEXT(" aims at the switching battler")),
					Action.SelectedTargetBattlerId.GetValue(), Switcher);
				TestTrue(*(Name + TEXT(" aims at its slot")), Action.Decision.GetActiveTargetId()
					== Queue[IndexOfBattler(Queue, Switcher)].OrderKey.ActingSlotId);
			}
			else
			{
				TestTrue(*(Name + TEXT(" keeps other targets")),
					Action.SelectedTargetBattlerId == Before.SelectedTargetBattlerId
						&& Action.Decision.GetActiveTargetId() == Before.Decision.GetActiveTargetId());
			}
		}
	}
	TestEqual(TEXT("every shape was checked"), Shapes, 5 * 5 * 5 * 5 - 1);

	TArray<FBattleLockedAction> Queue;
	FBattleActionOrderCandidate BadSwitch = MakeCandidate(0, EKind::Switch);
	BadSwitch.bInterceptsSwitch = true;
	TestFalse(TEXT("a switch cannot be marked"), TryLock({BadSwitch}, Queue));
	return true;
}

#endif

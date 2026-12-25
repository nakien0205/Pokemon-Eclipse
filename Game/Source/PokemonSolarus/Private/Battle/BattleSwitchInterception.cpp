#include "BattleSwitchInterception.h"

#include "Battle/BattleActionQueue.h"
#include "BattleState.h"

namespace BattleSwitchInterceptionPrivate
{
	int32 FindOpposingSwitch(
		const TConstArrayView<FBattleActionOrderCandidate> Ordered,
		const EBattleSide Side)
	{
		return Ordered.IndexOfByPredicate(
			[Side](const FBattleActionOrderCandidate& Candidate)
			{
				return Candidate.Decision.GetActionKind() == EBattleActionKind::Switch
					&& Candidate.OrderKey.ActingSlotId.GetSide() != Side;
			});
	}

	/** Replaces the chosen target by the switching battler. */
	bool TryAimAt(const FBattleActionOrderCandidate& Switcher, FBattleActionOrderCandidate& InOutInterceptor)
	{
		const FBattleDecision Chosen = InOutInterceptor.Decision;
		InOutInterceptor.SelectedTargetBattlerId = Switcher.Decision.GetActingBattlerId();
		return FBattleDecision::TryCreateFight(
			Chosen.GetStateVersion(),
			Chosen.GetDecisionOwnerTrainerId(),
			Chosen.GetActingBattlerId(),
			Chosen.GetMoveId(),
			Switcher.OrderKey.ActingSlotId,
			InOutInterceptor.Decision);
	}
}

bool FBattleSwitchInterception::TryApply(TArray<FBattleActionOrderCandidate>& InOutOrdered)
{
	using namespace BattleSwitchInterceptionPrivate;
	for (int32 Index = 0; Index < InOutOrdered.Num(); ++Index)
	{
		if (!InOutOrdered[Index].bInterceptsSwitch)
		{
			continue;
		}
		const int32 SwitchIndex = FindOpposingSwitch(
			InOutOrdered, InOutOrdered[Index].OrderKey.ActingSlotId.GetSide());
		// Every switch is ordered before every move, so a found switch stands in front.
		if (SwitchIndex == INDEX_NONE || SwitchIndex > Index)
		{
			continue;
		}
		FBattleActionOrderCandidate Interceptor = InOutOrdered[Index];
		if (!TryAimAt(InOutOrdered[SwitchIndex], Interceptor))
		{
			return false;
		}
		InOutOrdered.RemoveAt(Index);
		InOutOrdered.Insert(MoveTemp(Interceptor), SwitchIndex);
	}
	return true;
}

bool FBattleSwitchInterception::IsSwitchingOut(
	const TConstArrayView<FBattleLockedActionState> LockedActions,
	const FBattlerId BattlerId)
{
	return LockedActions.ContainsByPredicate(
		[BattlerId](const FBattleLockedActionState& Action)
		{
			return Action.Decision.GetActingBattlerId() == BattlerId
				&& Action.Decision.GetActionKind() == EBattleActionKind::Switch
				&& !Action.bStarted && !Action.bFinished;
		});
}

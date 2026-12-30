#include "BattleMoveLock.h"

#include "Battle/BattleDecision.h"
#include "Battle/BattleDefinitions.h"
#include "BattleState.h"
#include "Battle/BattleVolatile.h"
#include "BattleRampage.h"
#include "BattleRollout.h"
#include "BattleSleepAndCountdowns.h"

namespace BattleMoveLockPrivate
{
	bool Holds(const FBattleBattlerState& Battler, const FConditionId& LockId)
	{
		return Battler.Volatiles.ContainsByPredicate(
			[&LockId](const FBattleConditionState& Condition) { return Condition.ConditionId == LockId; });
	}
}

bool FBattleMoveLock::TryGetLockedMove(const FBattleBattlerState& Battler, FMoveId& OutMoveId)
{
	if (FBattleRampageRules::TryGetLockedMove(Battler, OutMoveId))
	{
		return true;
	}
	if (!Battler.LastMoveId.IsValid()
		|| (!BattleMoveLockPrivate::Holds(Battler, FBattleRolloutRules::GetConditionId())
			&& !BattleMoveLockPrivate::Holds(Battler, FBattleVolatileRules::GetUproarId())))
	{
		return false;
	}
	OutMoveId = Battler.LastMoveId;
	return true;
}

bool FBattleMoveLock::IsLockedTurn(const FBattleBattlerState& Battler, const FBattleMoveDefinition& Move)
{
	using namespace BattleMoveLockPrivate;
	return Battler.LastMoveId.IsValid()
		&& Battler.LastMoveId == Move.Id
		&& ((EnumHasAllFlags(Move.Flags, EBattleMoveFlags::RampageLock)
				&& Holds(Battler, FBattleRampageRules::GetConditionId()))
			|| (Move.PowerRule == EBattleMovePowerRule::RolloutHits
				&& Holds(Battler, FBattleRolloutRules::GetConditionId()))
			|| (BattleSleepAndCountdowns::IsUproarMove(Move)
				&& Holds(Battler, FBattleVolatileRules::GetUproarId())));
}

void FBattleMoveLock::FinishTurn(FBattleBattlerState& InOutBattler)
{
	const FConditionId LockIds[] = {
		FBattleRampageRules::GetConditionId(), FBattleRolloutRules::GetConditionId()};
	const auto IsLock = [&LockIds](const FBattleConditionState& Condition)
	{
		return Condition.ConditionId == LockIds[0] || Condition.ConditionId == LockIds[1];
	};
	InOutBattler.Volatiles.RemoveAll(
		[&IsLock](const FBattleConditionState& Condition)
		{
			return IsLock(Condition) && Condition.LayerCount == 0;
		});
	for (FBattleConditionState& Condition : InOutBattler.Volatiles)
	{
		if (IsLock(Condition))
		{
			Condition.LayerCount = 0;
		}
	}
}

void FBattleMoveLock::KeepOnlyTarget(
	const FMoveId& MoveId,
	const FActiveSlotId SlotId,
	FBattleDecisionRequestSpec& InOutSpec)
{
	if (InOutSpec.AutomaticallyTargetedMoveIds.Contains(MoveId)
		|| !InOutSpec.LegalMoveTargets.ContainsByPredicate(
			[&MoveId, SlotId](const FBattleMoveTargetOption& Option)
			{
				return Option.MoveId == MoveId && Option.ActiveSlotId == SlotId;
			}))
	{
		return;
	}
	InOutSpec.LegalMoveTargets.RemoveAll(
		[&MoveId, SlotId](const FBattleMoveTargetOption& Option)
		{
			return Option.MoveId == MoveId && Option.ActiveSlotId != SlotId;
		});
	InOutSpec.LegalActiveTargets.RemoveAll(
		[&InOutSpec](const FActiveSlotId Candidate)
		{
			return !InOutSpec.LegalMoveTargets.ContainsByPredicate(
				[Candidate](const FBattleMoveTargetOption& Option)
				{
					return Option.ActiveSlotId == Candidate;
				});
		});
}

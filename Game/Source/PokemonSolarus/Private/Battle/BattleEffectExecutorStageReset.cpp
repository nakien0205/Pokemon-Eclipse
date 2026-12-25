#include "BattleEffectExecutorContext.h"

#include "Battle/BattleState.h"

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::ApplyStageReset(
		const FBattleResolvedTarget& Target)
	{
		// A battler target is Clear Smog's; Haze targets the field.
		const FBattlerId OnlyBattlerId = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? Target.GetBattler().BattlerId : FBattlerId();
		for (const FBattleActivePositionState& Position : ActivePositions)
		{
			FBattleBattlerState* Battler = Position.bAvailable && Position.BattlerId.IsValid()
				&& (!OnlyBattlerId.IsValid() || Position.BattlerId == OnlyBattlerId)
				? FindMutableBattler(Position.BattlerId)
				: nullptr;
			if (Battler != nullptr && Battler->CurrentHP > 0 && !Battler->bFainted
				&& !Battler->bCaptured && !Battler->bRemoved)
			{
				Battler->Stages = FBattleStatStages();
			}
		}
		// The move succeeds even when every stage was already 0, so it always reports its change.
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}
}

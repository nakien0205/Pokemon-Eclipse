#include "BattleEffectExecutorContext.h"

#include "Battle/BattleState.h"
#include "Battle/BattleTransform.h"

// Applies the move Transform. The engine starts a copied Ability once the move's events are published.

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::ApplyTransform(
		const FBattleResolvedTarget& Target)
	{
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleActivePositionState* UserActive = FindActiveForBattler(Request.UserBattlerId);
		const FBattleBattlerState* Copied =
			Target.GetKind() == EBattleResolvedTargetKind::Battler
				? FindBattler(Target.GetBattler().BattlerId)
				: nullptr;
		if (User == nullptr || UserActive == nullptr || Copied == nullptr)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!FBattleTransformRules::CanTransform(*User, *Copied))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const bool bAbilityChanges = User->AbilityId != Copied->AbilityId;
		if ((bAbilityChanges
				&& !TryCleanupAbilityHooks(*User, EBattleTriggerCleanupReason::Removal))
			|| !FBattleTransformRules::TryApplyForm(
				State.Catalog, *Copied, NextConditionCreationOrdinal, *User)
			|| !TrySyncCopiedLaserFocus(*Copied, *User)
			|| (bAbilityChanges && !TryRegisterAbilityHooks(*User, *UserActive)))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}
}

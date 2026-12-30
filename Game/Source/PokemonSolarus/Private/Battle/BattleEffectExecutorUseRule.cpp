#include "BattleEffectExecutorContext.h"

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDirectDamage.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "BattleMoveUseRule.h"
#include "BattleReturnDamageTarget.h"
#include "BattleStockpile.h"
#include "BattleTurnHistory.h"

// Collects the battle facts of a move's use rule and fails the move before it runs. A move that
// returns damage fails here too when there is nothing to return. PP is already spent by then, and no accuracy, critical, or damage draw is made.

namespace BattleEffectExecutorUseRulePrivate
{
	/** The target has an unstarted Fight action with a damaging move; Struggle counts as one. */
	bool IsReadyingAttack(const FBattleEngineState& State, const FBattlerId TargetId)
	{
		const FBattleBattlerState* Target = State.FindBattler(TargetId);
		if (Target == nullptr || Target->Volatiles.ContainsByPredicate(
				[](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == FBattleVolatileRules::GetRechargeId();
				}))
		{
			return false;
		}
		return State.LockedActions.ContainsByPredicate(
			[&State, TargetId](const FBattleLockedActionState& Action)
			{
				if (Action.Decision.GetActingBattlerId() != TargetId
					|| Action.Decision.GetActionKind() != EBattleActionKind::Fight
					|| Action.bStarted || Action.bFinished)
				{
					return false;
				}
				if (Action.Decision.GetMoveId() == FBattleBuiltInMoveDefinitions::GetStruggleMoveId())
				{
					return true;
				}
				const FBattleMoveDefinition* Move = State.Catalog.FindMove(Action.Decision.GetMoveId());
				return Move != nullptr && Move->Category != EBattleMoveCategory::Status;
			});
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyUseRuleFailure(
		FBattleEffectExecutionResult& Result,
		bool& bOutFailed,
		EBattleEffectExecutorError& OutError) const
	{
		bOutFailed = false;
		const bool bReturnsDamage = Request.Move != nullptr
			&& FBattleDirectDamageRules::ReturnsDamage(FBattleDirectDamageRules::GetMoveKind(*Request.Move));
		if (Request.Move == nullptr
			|| ((Request.Move->UseRule == EBattleMoveUseRule::None
					|| FBattleMoveUseRules::IsCheckedBeforeUse(Request.Move->UseRule))
				&& !bReturnsDamage))
		{
			return true;
		}
		FBattleEventTarget EventTarget;
		if (Request.Targets.Num() != 1
			|| Request.Targets[0].GetKind() != EBattleResolvedTargetKind::Battler
			|| !TryBuildEventTarget(Request.Targets[0], EventTarget))
		{
			OutError = EBattleEffectExecutorError::InvalidTarget;
			return false;
		}
		FBattleMoveUseFacts Facts;
		switch (Request.Move->UseRule)
		{
		case EBattleMoveUseRule::FirstActionOnField:
			Facts.bUserStartedEarlierAction = FBattleTurnHistory(State.OrderedEvents, Request.TurnId)
				.HasStartedEarlierAction(Request.UserBattlerId, Request.ActionId);
			break;
		case EBattleMoveUseRule::TargetReadyingAttack:
			Facts.bTargetReadyingAttack = BattleEffectExecutorUseRulePrivate::IsReadyingAttack(
				State, EventTarget.BattlerId);
			break;
		case EBattleMoveUseRule::HasStockpile:
		{
			const FBattleBattlerState* User = State.FindBattler(Request.UserBattlerId);
			Facts.bUserHasStockpile = User != nullptr && FBattleStockpileRules::GetLayers(*User) > 0;
			break;
		}
		case EBattleMoveUseRule::UserAsleep:
		{
			const FBattleBattlerState* User = State.FindBattler(Request.UserBattlerId);
			Facts.bUserAsleep = User != nullptr
				&& User->MajorStatusId == FBattleMajorStatusRules::GetSleepId();
			break;
		}
		default:
			break;
		}
		FBattleReceivedHit ReturnedHit;
		const bool bNothingToReturn = bReturnsDamage
			&& (!FBattleReturnDamageTarget::TryFindReturnedHit(
					State, *Request.Move, Request.UserBattlerId, ReturnedHit)
				|| !FBattleReturnDamageTarget::IsReturnTarget(
					State, ReturnedHit, Request.Targets[0].GetBattler()));
		if (!bNothingToReturn && FBattleMoveUseRules::CanUse(Request.Move->UseRule, Facts))
		{
			return true;
		}
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::EffectFailed;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Failed;
		Event.Targets.Add(MoveTemp(EventTarget));
		Result.bValid = true;
		bOutFailed = true;
		return true;
	}
}

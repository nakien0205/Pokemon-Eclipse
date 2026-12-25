#include "BattleEffectExecutorContext.h"

#include "BattleEffectiveTypes.h"
#include "Battle/BattleState.h"
#include "BattleTypeLoss.h"

// Burn Up: it fails before it runs for a user without its type, and a hit takes that type away.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyTypeLossFailure(
		FBattleEffectExecutionResult& Result,
		bool& bOutPrevented,
		EBattleEffectExecutorError& OutError) const
	{
		bOutPrevented = false;
		if (Request.Move == nullptr || !BattleTypeLoss::LosesMoveType(*Request.Move))
		{
			return true;
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		const FBattleSpeciesFormDefinition* Species = User != nullptr
			? State.Catalog.FindSpeciesForm(User->SpeciesFormId) : nullptr;
		if (Species == nullptr)
		{
			OutError = EBattleEffectExecutorError::InvalidHookResult;
			return false;
		}
		if (BattleTypeLoss::CanUse(*Request.Move, FBattleEffectiveTypes::Resolve(*Species, *User)))
		{
			return true;
		}
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::EffectFailed;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Failed;
		FBattleEventTarget& EventTarget = Event.Targets.AddDefaulted_GetRef();
		EventTarget.TrainerId = User->TrainerId;
		EventTarget.BattlerId = User->BattlerId;
		EventTarget.ActiveSlotId = Request.UserSlotId;
		Result.bValid = true;
		bOutPrevented = true;
		return true;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyTypeLoss(
		const FBattleResolvedTarget& Target)
	{
		return ApplyMarkerVolatile(BattleTypeLoss::GetBurnedUpId(), Target);
	}
}

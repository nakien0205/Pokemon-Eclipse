#include "BattleEngineAbilityHealer.h"

#include "Battle/BattleAbility.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineTriggerRuntime.h"

void BattleEngineAbilityHealer::Resolve(
	FBattleEngineState& State,
	const FBattleTriggerEffectRequest& Request,
	const FBattleBattlerState& Holder,
	const FBattleActivePositionState& Active,
	const FResolutionId ResolutionId,
	TArray<FBattleEvent>& Events)
{
	using namespace BattleEngineEventsPrivate;
	using namespace BattleEngineTriggerRuntimePrivate;
	for (const FBattleActivePositionState& Position : State.ActivePositions)
	{
		FBattleBattlerState* Ally = Position.bAvailable
				&& Position.BattlerId != Holder.BattlerId
				&& Position.ActiveSlotId.GetSide() == Active.ActiveSlotId.GetSide()
			? State.FindMutableBattler(Position.BattlerId)
			: nullptr;
		if (Ally == nullptr || Ally->CurrentHP <= 0 || Ally->bFainted
			|| Ally->bCaptured || Ally->bRemoved
			|| !FBattleAbilityRules::ShouldHealerRoll(
				Holder.AbilityId, Holder.bAbilitySuppressed, Ally->MajorStatusId)
			|| !State.Random.IsValid())
		{
			continue;
		}
		FBattleRandomContext Context;
		Context.BattleId = State.Setup.GetBattleId();
		Context.TurnId = State.TurnId;
		Context.ResolutionId = ResolutionId;
		Context.RulePurpose = FBattleAbilityRules::GetHealerRulePurpose();
		FBattleRandomDraw Draw;
		TOptional<FBattleAbilityItemActivationFact> Fact;
		if (!State.Random->TryDrawUniform(0, 99, Context, Draw)
			|| Draw.Result >= FBattleAbilityRules::GetHealerChancePercent()
			|| !TryRecordAbilityActivation(
				State, Request, EBattleAbilityItemActivationOutcome::Applied, Fact)
			|| !Fact.IsSet()
			|| !TryCleanupMajorStatusTriggers(
				State, Ally->MajorStatusId, Ally->BattlerId,
				EBattleTriggerCleanupReason::Removal)
			|| (Ally->MajorStatusId == FBattleMajorStatusRules::GetSleepId()
				&& !TryClearNightmareOnWake(State, *Ally)))
		{
			continue;
		}
		Ally->MajorStatusId = FConditionId();

		FBattleEventTarget Target;
		Target.TrainerId = Ally->TrainerId;
		Target.BattlerId = Ally->BattlerId;
		Target.ActiveSlotId = Position.ActiveSlotId;
		FBattleEventSource Source;
		Source.TrainerId = Holder.TrainerId;
		Source.BattlerId = Holder.BattlerId;
		Source.ActiveSlotId = Active.ActiveSlotId;
		Source.DefinitionId = Holder.AbilityId.GetDefinitionId();
		Events.Add(MakeAbilityActivationEvent(
			State, ResolutionId, FActionId(), EBattleActionKind::Residual,
			Request, Fact.GetValue(), &Target));
		Events.Add(MakeResidualMutationEvent(
			State, ResolutionId, EBattleEventType::StatusChanged, Source, Target, 1, 0, -1));
	}
}

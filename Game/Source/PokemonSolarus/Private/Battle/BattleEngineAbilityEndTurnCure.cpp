#include "BattleEngineAbilityEndTurnCure.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleFieldSideConditions.h"
#include "BattleEngineCommon.h"
#include "BattleEngineEvents.h"
#include "BattleEngineTriggerRuntime.h"

namespace BattleEngineAbilityEndTurnCurePrivate
{
	using namespace BattleEngineEventsPrivate;
	using namespace BattleEngineTriggerRuntimePrivate;

	bool DoesShedSkinCure(
		FBattleEngineState& State,
		const FBattleBattlerState& Holder,
		const FResolutionId ResolutionId)
	{
		if (!FBattleAbilityRules::ShouldShedSkinRoll(
				Holder.AbilityId, Holder.bAbilitySuppressed, Holder.MajorStatusId)
			|| !State.Random.IsValid())
		{
			return false;
		}
		FBattleRandomContext Context;
		Context.BattleId = State.Setup.GetBattleId();
		Context.TurnId = State.TurnId;
		Context.ResolutionId = ResolutionId;
		Context.RulePurpose = FBattleAbilityRules::GetShedSkinRulePurpose();
		FBattleRandomDraw Draw;
		return State.Random->TryDrawUniform(
				0, FBattleAbilityRules::GetShedSkinChanceDenominator() - 1, Context, Draw)
			&& Draw.Result == 0;
	}

	bool DoesHydrationCure(
		FBattleEngineState& State,
		const FBattleBattlerState& Holder,
		const FActiveSlotId ActiveSlotId)
	{
		const FConditionId RainId = FBattleFieldSideConditionRules::GetRainId();
		bool bRainEffective = false;
		return State.Field.Weather.IsSet()
			&& State.Field.Weather.GetValue().ConditionId == RainId
			&& TryIsFieldSideConditionActiveForPhase(
				State, RainId, TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeDamage, ActiveSlotId, bRainEffective)
			&& FBattleAbilityRules::ShouldHydrationCure(
				Holder.AbilityId, Holder.bAbilitySuppressed, bRainEffective,
				Holder.MajorStatusId);
	}
}

void BattleEngineAbilityEndTurnCure::Resolve(
	FBattleEngineState& State,
	const FBattleTriggerEffectRequest& Request,
	FBattleBattlerState& Holder,
	const FBattleActivePositionState& Active,
	const FResolutionId ResolutionId,
	TArray<FBattleEvent>& Events)
{
	using namespace BattleEngineAbilityEndTurnCurePrivate;
	TOptional<FBattleAbilityItemActivationFact> Fact;
	if ((!DoesShedSkinCure(State, Holder, ResolutionId)
			&& !DoesHydrationCure(State, Holder, Active.ActiveSlotId))
		|| !TryRecordAbilityActivation(
			State, Request, EBattleAbilityItemActivationOutcome::Applied, Fact)
		|| !Fact.IsSet()
		|| !TryCleanupMajorStatusTriggers(
			State, Holder.MajorStatusId, Holder.BattlerId,
			EBattleTriggerCleanupReason::Removal)
		|| (Holder.MajorStatusId == FBattleMajorStatusRules::GetSleepId()
			&& !TryClearNightmareOnWake(State, Holder)))
	{
		return;
	}
	Holder.MajorStatusId = FConditionId();

	FBattleEventTarget Target;
	Target.TrainerId = Holder.TrainerId;
	Target.BattlerId = Holder.BattlerId;
	Target.ActiveSlotId = Active.ActiveSlotId;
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

#include "BattleEngineResidualHealing.h"

#include "BattleEngineEvents.h"

namespace BattleEngineResidualHealingPrivate
{
	constexpr int32 HealDivisor = 16;
}

void BattleEngineResidualHealing::Resolve(
	FBattleEngineState& State,
	const FConditionId& ConditionId,
	FBattleBattlerState& Holder,
	const FBattleActivePositionState& Active,
	const FResolutionId ResolutionId,
	TArray<FBattleEvent>& Events)
{
	const int32 MaximumHP = Holder.PermanentStats.MaxHP;
	const int32 PreviousHP = Holder.CurrentHP;
	const int32 Healed = FMath::Min(
		FMath::Max(1, MaximumHP / BattleEngineResidualHealingPrivate::HealDivisor),
		MaximumHP - PreviousHP);
	if (Healed <= 0)
	{
		return;
	}
	Holder.CurrentHP += Healed;

	FBattleEventTarget Target;
	Target.TrainerId = Holder.TrainerId;
	Target.BattlerId = Holder.BattlerId;
	Target.ActiveSlotId = Active.ActiveSlotId;
	FBattleEventSource Source;
	Source.TrainerId = Holder.TrainerId;
	Source.BattlerId = Holder.BattlerId;
	Source.ActiveSlotId = Active.ActiveSlotId;
	Source.DefinitionId = ConditionId.GetDefinitionId();
	for (const EBattleEventType Type : {EBattleEventType::Healing, EBattleEventType::HPChanged})
	{
		Events.Add(BattleEngineEventsPrivate::MakeResidualMutationEvent(
			State, ResolutionId, Type, Source, Target, PreviousHP, Holder.CurrentHP, Healed));
	}
}

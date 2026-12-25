#include "BattleEffectExecutorContext.h"

#include "Battle/BattleFieldSideConditions.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::HasFieldEffect(const FConditionId& ConditionId) const
	{
		return Field.Effects.ContainsByPredicate(
			[&ConditionId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == ConditionId;
			});
	}

	bool FStateExecutionContext::TryAppendFieldEffectPowerModifiers(
		const FBattleMoveDefinition& Move,
		const FActiveSlotId TargetSlotId,
		FBattleFinalDamageInput& InOutInput)
	{
		for (const FConditionId& EffectId : {
			FBattleFieldSideConditionRules::GetWaterSportId(),
			FBattleFieldSideConditionRules::GetMudSportId()})
		{
			const int32 ModifierQ12 =
				FBattleFieldSideConditionRules::GetFieldEffectPowerModifierQ12(EffectId, Move.Type);
			if (ModifierQ12 == FBattleFieldSideConditionRules::GetNeutralModifierQ12()
				|| !HasFieldEffect(EffectId))
			{
				continue;
			}
			bool bActive = false;
			if (!TryIsFieldSideConditionActiveForPhase(
					EffectId, TOptional<EBattleSide>(), EBattleTriggerPhase::BeforeDamage,
					TargetSlotId, bActive))
			{
				return false;
			}
			if (bActive)
			{
				InOutInput.PowerModifiers.Add({EffectId.GetDefinitionId(), ModifierQ12, false});
			}
		}
		return true;
	}
}

#include "BattleEffectExecutorContext.h"

#include "BattleItemDamageBoost.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryAppendItemDamageBoost(
		const FBattleMoveDefinition& Move,
		const FBattleBattlerState& User,
		const EBattleAbilityItemHookPoint HookPoint,
		const bool bActualDamageBuild,
		FBattleFinalDamageInput& InOutInput)
	{
		const FItemId ItemId = User.HeldItem.CurrentItemId;
		if (!ItemId.IsValid() || User.HeldItem.bConsumed || User.HeldItem.bTemporarilyRemoved)
		{
			return true;
		}
		const FBattleItemDamageBoost* Boost = FBattleItemDamageBoosts::Find(ItemId);
		if (Boost == nullptr || Boost->HookPoint != HookPoint)
		{
			return true;
		}
		FBattleItemDamageBoostFacts Facts;
		Facts.MoveType = Move.Type;
		Facts.MoveCategory = Move.Category;
		Facts.TypeEffectiveness = InOutInput.TypeEffectiveness;
		Facts.bSuppressed = User.HeldItem.bSuppressed;
		if (!FBattleItemDamageBoosts::Applies(*Boost, Facts))
		{
			return true;
		}
		const FBattleDamageModifier Modifier{ItemId.GetDefinitionId(), Boost->ModifierQ12, false};
		if (HookPoint == EBattleAbilityItemHookPoint::FinalDamage)
		{
			InOutInput.FinalModifiers.Add(Modifier);
		}
		else
		{
			InOutInput.PowerModifiers.Add(Modifier);
		}
		if (!bActualDamageBuild)
		{
			return true;
		}
		FBattleBattlerState* MutableUser = FindMutableBattler(User.BattlerId);
		FBattleAbilityItemEffectRequest ItemRequest;
		return MutableUser != nullptr
			&& TryGetItemEffectRequest(
				*MutableUser, EBattleTriggerPhase::BeforeDamage, HookPoint, ItemRequest)
			&& TryRecordItemActivation(
				ItemRequest, EBattleAbilityItemActivationOutcome::Applied, *MutableUser, ItemId);
	}
}

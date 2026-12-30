#pragma once

#include "Battle/BattleAbility.h"
#include "Battle/BattleState.h"

/** Answers whether an active opponent's Unnerve currently keeps a battler from eating Berries. */
namespace BattleUnnerve
{
	inline bool IsActiveAgainst(
		const TArray<FBattleActivePositionState>& ActivePositions,
		const TArray<FBattleBattlerState>& Battlers,
		const FBattlerId BattlerId)
	{
		const FBattleActivePositionState* Holder = ActivePositions.FindByPredicate(
			[BattlerId](const FBattleActivePositionState& Position)
			{
				return Position.bAvailable && Position.BattlerId == BattlerId;
			});
		return Holder != nullptr && ActivePositions.ContainsByPredicate(
			[Holder, &Battlers](const FBattleActivePositionState& Position)
			{
				return Position.bAvailable && Position.BattlerId.IsValid()
					&& Position.ActiveSlotId.GetSide() != Holder->ActiveSlotId.GetSide()
					&& Battlers.ContainsByPredicate(
						[&Position](const FBattleBattlerState& Battler)
						{
							return Battler.BattlerId == Position.BattlerId
								&& Battler.CurrentHP > 0 && !Battler.bFainted
								&& !Battler.bCaptured && !Battler.bRemoved
								&& FBattleAbilityRules::ShouldUnnerveStopBerry(
									Battler.AbilityId, Battler.bAbilitySuppressed);
						});
			});
	}

	/**
	 * Whether any battler brought the Ability into the battle, so Berry rechecks can be skipped otherwise.
	 * Every copy comes from such an owner, and an owner still counts after a move replaced its Ability.
	 */
	inline bool IsPresentInBattle(const TArray<FBattleBattlerState>& Battlers)
	{
		return Battlers.ContainsByPredicate(
			[](const FBattleBattlerState& Battler)
			{
				return Battler.GetOwnAbilityId() == FBattleAbilityRules::GetUnnerveId();
			});
	}
}

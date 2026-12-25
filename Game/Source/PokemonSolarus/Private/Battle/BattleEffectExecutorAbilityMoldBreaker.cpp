#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryIsDefenderAbilityHookIgnored(
		const FBattleBattlerState& User,
		const FBattleBattlerState& Defender,
		const EBattleTriggerPhase Phase,
		const EBattleAbilityItemHookPoint HookPoint,
		bool& bOutIgnored) const
	{
		bOutIgnored = false;
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		if (!FBattleAbilityRules::TryGetHookDefinitionsForPhase(Defender.AbilityId, Phase, Hooks))
		{
			return false;
		}
		const FBattleAbilityItemHookDefinition* Hook = Hooks.FindByPredicate(
			[HookPoint](const FBattleAbilityItemHookDefinition& Candidate)
			{
				return Candidate.HookPoint == HookPoint;
			});
		if (Hook == nullptr)
		{
			return false;
		}
		bOutIgnored = FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
			User.AbilityId, User.bAbilitySuppressed, Defender.AbilityId, *Hook);
		return true;
	}
}

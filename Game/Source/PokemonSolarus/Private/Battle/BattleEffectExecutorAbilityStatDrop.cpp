#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleStatStages.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryPreventStatDropByAbility(
		const FBattleMoveEffectDescriptor& Effect,
		const FBattleResolvedTarget& Target,
		const bool bRecordActivation,
		bool& bOutPrevented)
	{
		bOutPrevented = false;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler
			|| Effect.Kind != EBattleMoveEffectKind::ModifyStatStage
			|| Effect.MagnitudeNumerator >= 0)
		{
			return true;
		}
		const FBattleBattlerState* Defender = FindBattler(Target.GetBattler().BattlerId);
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (Defender == nullptr || User == nullptr)
		{
			return false;
		}
		const bool bOtherSource = Defender->BattlerId != User->BattlerId;
		if (!FBattleAbilityRules::ShouldPreventStatDropByAbility(
				Defender->AbilityId, false, false, bOtherSource,
				Effect.Stat, Effect.MagnitudeNumerator))
		{
			return true;
		}
		const FBattleActivePositionState* Active = FindActiveForBattler(Defender->BattlerId);
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		if (Active == nullptr || !Active->bAvailable
			|| Active->ActiveSlotId != Target.GetBattler().ActiveSlotId
			|| !FBattleAbilityRules::TryGetHookDefinitionsForPhase(
				Defender->AbilityId, EBattleTriggerPhase::AfterHit, Hooks))
		{
			return false;
		}
		const FBattleAbilityItemHookDefinition* Hook = Hooks.FindByPredicate(
			[](const FBattleAbilityItemHookDefinition& Candidate)
			{
				return Candidate.HookPoint == EBattleAbilityItemHookPoint::EffectApplication;
			});
		if (Hook == nullptr)
		{
			return false;
		}
		const bool bIgnored = FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
			User->AbilityId, User->bAbilitySuppressed, Defender->AbilityId, *Hook);
		bOutPrevented = FBattleAbilityRules::ShouldPreventStatDropByAbility(
			Defender->AbilityId, Defender->bAbilitySuppressed, bIgnored, bOtherSource,
			Effect.Stat, Effect.MagnitudeNumerator);
		if (!bOutPrevented || !bRecordActivation)
		{
			return true;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		return TryGetAbilityEffectRequest(*Defender,
				EBattleTriggerPhase::AfterHit,
				EBattleAbilityItemHookPoint::EffectApplication, AbilityRequest)
			&& TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, *Defender);
	}
}

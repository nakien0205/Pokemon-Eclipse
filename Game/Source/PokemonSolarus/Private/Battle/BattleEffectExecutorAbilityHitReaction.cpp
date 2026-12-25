#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleActionQueue.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

// Abilities that answer a damaging move that reached their holder, Gen VII rules: Cursed Body
// may disable the attacking move, Aftermath hurts the attacker after a contact knockout, and
// Liquid Ooze turns drained HP into damage.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryBuildUserTarget(FBattleResolvedTarget& OutTarget) const
	{
		FBattleBattlerTarget UserFacts;
		UserFacts.BattlerId = Request.UserBattlerId;
		UserFacts.ActiveSlotId = Request.UserSlotId;
		return FBattleResolvedTarget::TryCreateBattler(UserFacts, OutTarget);
	}

	bool FStateExecutionContext::TryDrawHitReaction(
		const FBattleBattlerState& Holder,
		const FBattleResolvedTarget& Victim,
		const TCHAR* Purpose,
		const uint16 HitIndex,
		bool& bOutPassed)
	{
		bOutPassed = false;
		FBattleEventSource Source;
		FBattleEventTarget EventTarget;
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		if (ExecutionResult == nullptr
			|| !TryBuildAbilityEventSource(Holder, Source)
			|| !TryBuildEventTarget(Victim, EventTarget)
			|| !FDefinitionId::TryCreate(FName(Purpose), RandomContext.RulePurpose))
		{
			return false;
		}
		FBattleRandomDraw Draw;
		if (!Random.TryDrawUniform(0, 99, RandomContext, Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return false;
		}
		bOutPassed = Draw.Result < FBattleAbilityRules::GetHitReactionChancePercent();
		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::RandomCheck;
		Event.Cause = EBattleEventCause::Rule;
		Event.Outcome = bOutPassed
			? EBattleEffectExecutionOutcome::Applied
			: EBattleEffectExecutionOutcome::ChanceFailed;
		Event.SourceOverride = MoveTemp(Source);
		Event.Targets.Add(MoveTemp(EventTarget));
		Event.NumericBefore = static_cast<int64>(Draw.InclusiveMinimum);
		Event.NumericAfter = static_cast<int64>(Draw.Result);
		Event.NumericDelta = static_cast<int64>(Draw.InclusiveMaximum);
		Event.HitIndex = HitIndex;
		Event.HitCount = static_cast<uint16>(1);
		return true;
	}

	bool FStateExecutionContext::TryDamageUserByAbility(
		const FBattleBattlerState& Holder,
		const int32 Damage)
	{
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User == nullptr)
		{
			return false;
		}
		if (Damage <= 0 || User->CurrentHP <= 0 || User->bFainted)
		{
			return true;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		if (FBattleAbilityRules::ShouldMagicGuardPreventDamage(
				User->AbilityId, EBattleHPChangeSourceKind::Ability, User->bAbilitySuppressed))
		{
			return TryGetAbilityEffectRequest(*User, EBattleTriggerPhase::AfterDamage,
					EBattleAbilityItemHookPoint::AfterDamage, AbilityRequest)
				&& TryRecordAbilityActivation(AbilityRequest,
					EBattleAbilityItemActivationOutcome::Applied, *User);
		}
		FBattleResolvedTarget UserTarget;
		FBattleEventSource Source;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr
			|| !TryBuildUserTarget(UserTarget)
			|| !TryBuildAbilityEventSource(Holder, Source)
			|| !TryBuildEventTarget(UserTarget, EventTarget)
			|| !TryGetAbilityEffectRequest(Holder, EBattleTriggerPhase::AfterDamage,
				EBattleAbilityItemHookPoint::AfterDamage, AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, Holder))
		{
			return false;
		}
		const FBattleEffectHookResult Applied = ApplyHpDelta(UserTarget, -Damage);
		if (Applied.Outcome != EBattleEffectExecutionOutcome::Applied)
		{
			return false;
		}
		// No hit index: this damage is not one of the move's hits.
		for (const EBattleEventType Type : {EBattleEventType::Damage, EBattleEventType::HPChanged})
		{
			FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
			Event.Type = Type;
			Event.Cause = EBattleEventCause::Rule;
			Event.Outcome = EBattleEffectExecutionOutcome::Applied;
			Event.SourceOverride = Source;
			Event.Targets.Add(EventTarget);
			Event.NumericBefore = Applied.NumericBefore;
			Event.NumericAfter = Applied.NumericAfter;
			Event.NumericDelta = Applied.NumericDelta;
		}
		RunImmediateUpdate(UserTarget);
		return IsRuntimeValid();
	}

	bool FStateExecutionContext::TryApplyHitReactionAbility(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		const bool bReachedHolder,
		const uint16 HitIndex)
	{
		const FBattleBattlerState* Holder = FindBattler(Target.GetBattler().BattlerId);
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (Holder == nullptr || User == nullptr)
		{
			return false;
		}
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(Holder->AbilityId);
		if (Holder->BattlerId == User->BattlerId
			|| (Kind != EBattleAbilityKind::CursedBody && Kind != EBattleAbilityKind::Aftermath))
		{
			return true;
		}
		const bool bUserLiving = User->CurrentHP > 0 && !User->bFainted;
		if (Kind == EBattleAbilityKind::Aftermath)
		{
			const bool bContactKnockout = bReachedHolder && Holder->CurrentHP <= 0
				&& EnumHasAllFlags(Move.Flags, EBattleMoveFlags::MakesContact);
			if (!bContactKnockout || !bUserLiving)
			{
				return true;
			}
			const FBattleBattlerState* DampHolder = nullptr;
			FActiveSlotId DampSlotId;
			return TryFindActiveDampHolder(DampHolder, DampSlotId)
				&& TryDamageUserByAbility(*Holder, FBattleAbilityRules::GetAftermathDamage(
					Holder->AbilityId, Holder->bAbilitySuppressed, bContactKnockout,
					DampHolder != nullptr, User->PermanentStats.MaxHP));
		}

		if (!FBattleAbilityRules::ShouldCursedBodyDraw(
				Holder->AbilityId, Holder->bAbilitySuppressed, bReachedHolder,
				Move.Id == FBattleBuiltInMoveDefinitions::GetStruggleMoveId(), bUserLiving,
				HasVolatile(*User, FBattleVolatileRules::GetDisableId())))
		{
			return true;
		}
		FBattleResolvedTarget UserTarget;
		bool bPassed = false;
		if (!TryBuildUserTarget(UserTarget)
			|| !TryDrawHitReaction(
				*Holder, UserTarget, TEXT("Rule.Ability.CursedBody.Hit"), HitIndex, bPassed))
		{
			return false;
		}
		if (!bPassed)
		{
			return true;
		}
		FBattleMoveEffectDescriptor DisableEffect;
		DisableEffect.Kind = EBattleMoveEffectKind::ApplyCondition;
		DisableEffect.ConditionId = FBattleVolatileRules::GetDisableId();
		const FBattleEffectHookResult Applied = ApplyCondition(DisableEffect, UserTarget);
		if (!IsRuntimeValid())
		{
			return false;
		}
		if (Applied.Outcome != EBattleEffectExecutionOutcome::Applied)
		{
			return true;  // Disable fails on a move that just spent its last PP.
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		FBattleEventSource Source;
		FBattleEventTarget EventTarget;
		if (!TryGetAbilityEffectRequest(*Holder, EBattleTriggerPhase::AfterDamage,
				EBattleAbilityItemHookPoint::AfterDamage, AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, *Holder)
			|| !TryBuildAbilityEventSource(*Holder, Source)
			|| !TryBuildEventTarget(UserTarget, EventTarget))
		{
			return false;
		}
		FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
		Event.Type = EBattleEventType::StatusChanged;
		Event.Cause = EBattleEventCause::Rule;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.SourceOverride = MoveTemp(Source);
		Event.Targets.Add(MoveTemp(EventTarget));
		Event.AffectedConditionId = DisableEffect.ConditionId;
		Event.NumericBefore = 0;
		Event.NumericAfter = 1;
		Event.NumericDelta = 1;
		Event.HitIndex = HitIndex;
		Event.HitCount = static_cast<uint16>(1);
		RunImmediateUpdate(UserTarget);
		return IsRuntimeValid();
	}

	bool FStateExecutionContext::IsDrainReversed(const FBattleResolvedTarget& DrainedTarget) const
	{
		const FBattleBattlerState* Drained =
			DrainedTarget.GetKind() == EBattleResolvedTargetKind::Battler
				? FindBattler(DrainedTarget.GetBattler().BattlerId) : nullptr;
		return Drained != nullptr && FBattleAbilityRules::ShouldLiquidOozeReverseDrain(
			Drained->AbilityId, Drained->bAbilitySuppressed);
	}

	bool FStateExecutionContext::TryApplyReversedDrain(
		const FBattleResolvedTarget& DrainedTarget,
		const int32 Damage)
	{
		const FBattleBattlerState* Drained =
			FindBattler(DrainedTarget.GetBattler().BattlerId);
		return Drained != nullptr && TryDamageUserByAbility(*Drained, Damage);
	}
}

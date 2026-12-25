#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleDirectDamage.h"

// Defender abilities that nullify an incoming move before type immunity (Gen VII onTryHit):
// Water Absorb, Volt Absorb, and Dry Skin absorb their type and restore 1/4 HP; Sturdy
// blocks one-hit knockout moves; Overcoat blocks powder moves; Soundproof blocks sound
// moves. Lightning Rod and Flash Fire stay in AbilityItems.

namespace BattleEffectExecutorAbilityMoveImmunityPrivate
{
	FBattleEventSource MakeAbilitySource(
		const FBattleBattlerState& Holder,
		const FBattleActivePositionState& Active)
	{
		FBattleEventSource Source;
		Source.TrainerId = Holder.TrainerId;
		Source.BattlerId = Holder.BattlerId;
		Source.ActiveSlotId = Active.ActiveSlotId;
		Source.DefinitionId = Holder.AbilityId.GetDefinitionId();
		return Source;
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryIsAbilityHookIgnoredForMove(
		const FBattleBattlerState& Holder,
		const EBattleTriggerPhase Phase,
		const EBattleAbilityItemHookPoint HookPoint,
		bool& bOutIgnored) const
	{
		bOutIgnored = false;
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User == nullptr)
		{
			return false;
		}
		if (User->BattlerId == Holder.BattlerId)
		{
			return true;
		}
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		if (!FBattleAbilityRules::TryGetHookDefinitionsForPhase(Holder.AbilityId, Phase, Hooks))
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
			User->AbilityId, User->bAbilitySuppressed, Holder.AbilityId, *Hook);
		return true;
	}

	bool FStateExecutionContext::TryApplyAbilityMoveImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		FBattleBattlerState& Defender,
		const FBattleActivePositionState& Active,
		EBattlePreTypeAbilityImmunityOutcome& OutOutcome)
	{
		using namespace BattleEffectExecutorAbilityMoveImmunityPrivate;
		OutOutcome = EBattlePreTypeAbilityImmunityOutcome::NotApplicable;
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(Defender.AbilityId);
		if ((Kind != EBattleAbilityKind::WaterAbsorb && Kind != EBattleAbilityKind::VoltAbsorb
				&& Kind != EBattleAbilityKind::DrySkin && Kind != EBattleAbilityKind::Sturdy
				&& Kind != EBattleAbilityKind::Overcoat && Kind != EBattleAbilityKind::Soundproof)
			|| Defender.BattlerId == Request.UserBattlerId)
		{
			return true;
		}
		bool bIgnored = false;
		if (!TryIsAbilityHookIgnoredForMove(Defender, EBattleTriggerPhase::BeforeHit,
				EBattleAbilityItemHookPoint::TypeImmunity, bIgnored))
		{
			return false;
		}
		bool bImmune = false;
		bool bHeals = false;
		if (Kind == EBattleAbilityKind::Sturdy)
		{
			bImmune = FBattleAbilityRules::ShouldSturdyBlockOneHitKnockout(
				Defender.AbilityId, Defender.bAbilitySuppressed, bIgnored,
				FBattleDirectDamageRules::GetMoveKind(Move)
					== EBattleDirectDamageKind::OneHitKnockOut);
		}
		else if (Kind == EBattleAbilityKind::Overcoat)
		{
			bImmune = FBattleAbilityRules::ShouldOvercoatBlockMove(
				Defender.AbilityId, Defender.bAbilitySuppressed, bIgnored,
				EnumHasAllFlags(Move.Flags, EBattleMoveFlags::Powder));
		}
		else if (Kind == EBattleAbilityKind::Soundproof)
		{
			bImmune = FBattleAbilityRules::ShouldSoundproofBlockMove(
				Defender.AbilityId, Defender.bAbilitySuppressed, bIgnored,
				EnumHasAllFlags(Move.Flags, EBattleMoveFlags::Sound));
		}
		else
		{
			FBattleAbilityProtectionFacts Facts;
			Facts.AbilityId = Defender.AbilityId;
			Facts.MoveType = Move.Type;
			Facts.bOpponentSource = Request.UserSlotId.GetSide()
				!= Target.GetBattler().ActiveSlotId.GetSide();
			Facts.bSuppressed = Defender.bAbilitySuppressed;
			Facts.bIgnored = bIgnored;
			bImmune = FBattleAbilityRules::ShouldAbsorbMove(Facts);
			bHeals = bImmune;
		}
		if (!bImmune)
		{
			return true;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		if (!TryGetAbilityEffectRequest(Defender, EBattleTriggerPhase::BeforeHit,
				EBattleAbilityItemHookPoint::TypeImmunity, AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, Defender))
		{
			return false;
		}
		if (bHeals)
		{
			const FBattleEffectHookResult Healed = ApplyHpDelta(
				Target, FBattleAbilityRules::GetAbsorbHealAmount(Defender.PermanentStats.MaxHP));
			if (Healed.Outcome == EBattleEffectExecutionOutcome::Applied && Healed.bStateMutated)
			{
				FBattleEventTarget EventTarget;
				if (ExecutionResult == nullptr || !TryBuildEventTarget(Target, EventTarget))
				{
					return false;
				}
				for (const EBattleEventType Type : {EBattleEventType::Healing, EBattleEventType::HPChanged})
				{
					FBattleEffectExecutionEvent& Event = ExecutionResult->Events.AddDefaulted_GetRef();
					Event.Type = Type;
					Event.Cause = EBattleEventCause::Rule;
					Event.Outcome = EBattleEffectExecutionOutcome::Applied;
					Event.Targets.Add(EventTarget);
					Event.NumericBefore = Healed.NumericBefore;
					Event.NumericAfter = Healed.NumericAfter;
					Event.NumericDelta = Healed.NumericDelta;
					Event.SourceOverride = MakeAbilitySource(Defender, Active);
				}
			}
			else if (Healed.Outcome != EBattleEffectExecutionOutcome::Capped
				&& Healed.Outcome != EBattleEffectExecutionOutcome::Prevented)
			{
				return false;
			}
		}
		OutOutcome = EBattlePreTypeAbilityImmunityOutcome::Immune;
		return true;
	}
}

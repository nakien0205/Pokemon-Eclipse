#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleFieldSideConditions.h"

namespace BattleEffectExecutorAbilityAttackerPrivate
{
	bool IsAttackerModifierKind(const EBattleAbilityKind Kind)
	{
		return Kind == EBattleAbilityKind::Hustle || Kind == EBattleAbilityKind::SolarPower
			|| Kind == EBattleAbilityKind::SheerForce || Kind == EBattleAbilityKind::SandForce
			|| Kind == EBattleAbilityKind::Analytic || Kind == EBattleAbilityKind::IronFist;
	}

	bool HasSecondaryEffects(const FBattleMoveDefinition& Move)
	{
		return Move.Effects.ContainsByPredicate([](const FBattleMoveEffectDescriptor& Effect)
			{
				return Effect.ChanceDenominator == 100
					&& Effect.ChanceNumerator >= 1 && Effect.ChanceNumerator <= 100;
			});
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::IsLastToMoveThisTurn(const FBattlerId UserBattlerId) const
	{
		for (const FBattleLockedActionState& Action : State.LockedActions)
		{
			const FBattlerId ActorId = Action.Decision.GetActingBattlerId();
			if (ActorId == UserBattlerId || Action.bStarted || Action.bFinished
				|| Action.Decision.GetActionKind() != EBattleActionKind::Fight)
			{
				continue;
			}
			const FBattleBattlerState* Actor = FindBattler(ActorId);
			if (Actor != nullptr && FindActiveForBattler(ActorId) != nullptr
				&& Actor->CurrentHP > 0 && !Actor->bFainted)
			{
				return false;
			}
		}
		return true;
	}

	bool FStateExecutionContext::TryAppendAttackerAbilityModifiers(
		const FBattleMoveDefinition& Move,
		const FBattleBattlerState& User,
		const FActiveSlotId TargetSlotId,
		const bool bActualDamageBuild,
		FBattleFinalDamageInput& InOutInput)
	{
		using namespace BattleEffectExecutorAbilityAttackerPrivate;
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(User.AbilityId);
		if (!IsAttackerModifierKind(Kind))
		{
			return true;
		}
		FBattleAttackerAbilityModifierFacts Facts;
		Facts.AbilityId = User.AbilityId;
		Facts.MoveType = Move.Type;
		Facts.MoveCategory = Move.Category;
		Facts.bSuppressed = User.bAbilitySuppressed;
		Facts.bMoveHasSecondaryEffects = HasSecondaryEffects(Move);
		Facts.bMovesLast = IsLastToMoveThisTurn(User.BattlerId);
		Facts.bPunchMove = EnumHasAllFlags(Move.Flags, EBattleMoveFlags::Punch);
		// Weather is read only on actual hits, like the weather damage modifier.
		const FConditionId WeatherId = GetWeatherId();
		bool bWeatherActive = false;
		if (bActualDamageBuild && WeatherId.IsValid()
			&& FBattleFieldSideConditionRules::IsCanonical(WeatherId)
			&& !TryIsFieldSideConditionActiveForPhase(
				WeatherId, TOptional<EBattleSide>(), EBattleTriggerPhase::BeforeDamage,
				TargetSlotId, bWeatherActive))
		{
			return false;
		}
		Facts.bSunEffective = bWeatherActive
			&& WeatherId == FBattleFieldSideConditionRules::GetSunId();
		Facts.bSandstormEffective = bWeatherActive
			&& WeatherId == FBattleFieldSideConditionRules::GetSandstormId();

		FBattleAttackerAbilityModifierResult Result;
		FBattleAbilityRules::EvaluateAttackerAbilityModifier(Facts, Result);
		if (!Result.bApplies)
		{
			return true;
		}
		const FBattleDamageModifier Modifier{
			User.AbilityId.GetDefinitionId(), Result.ModifierQ12, false};
		if (Result.HookPoint == EBattleAbilityItemHookPoint::OffensiveStat)
		{
			InOutInput.OffensiveStatModifiers.Add(Modifier);
		}
		else
		{
			InOutInput.PowerModifiers.Add(Modifier);
		}
		if (!bActualDamageBuild)
		{
			return true;
		}
		if (Kind == EBattleAbilityKind::SheerForce)
		{
			bSheerForceBoostAppliedThisMove = true;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		return TryGetAbilityEffectRequest(
				User, EBattleTriggerPhase::BeforeDamage, Result.HookPoint, AbilityRequest)
			&& TryRecordAbilityActivation(
				AbilityRequest, EBattleAbilityItemActivationOutcome::Applied, User);
	}
}

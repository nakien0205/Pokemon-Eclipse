#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "BattleEffectiveTypes.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryApplyReachedContactAbility(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		const int64 ActualRemoved,
		const bool bAffectsSubstitute,
		const uint16 HitIndex)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return true;
		}
		const FBattleBattlerState* Holder = FindBattler(Target.GetBattler().BattlerId);
		const FBattleBattlerState* Attacker = FindBattler(Request.UserBattlerId);
		const FBattleActivePositionState* HolderActive = Holder != nullptr
			? FindActiveForBattler(Holder->BattlerId) : nullptr;
		const FBattleActivePositionState* AttackerActive = Attacker != nullptr
			? FindActiveForBattler(Attacker->BattlerId) : nullptr;
		if (Holder == nullptr || Attacker == nullptr || HolderActive == nullptr
			|| AttackerActive == nullptr || !HolderActive->bAvailable
			|| !AttackerActive->bAvailable
			|| HolderActive->ActiveSlotId != Target.GetBattler().ActiveSlotId
			|| AttackerActive->ActiveSlotId != Request.UserSlotId)
		{
			return false;
		}
		const bool bReachedHolder = DidHitReachHolder(ActualRemoved, bAffectsSubstitute);
		FBattleAbilityContactFacts Facts;
		Facts.AbilityId = Holder->AbilityId;
		Facts.bReachedHolder = bReachedHolder
			&& HolderActive->ActiveSlotId.GetSide()
				!= AttackerActive->ActiveSlotId.GetSide();
		Facts.bDamagingContact = EnumHasAllFlags(
			Move.Flags, EBattleMoveFlags::MakesContact);
		Facts.bSuppressed = Holder->bAbilitySuppressed;
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(Holder->AbilityId);
		bool bAttackerGrassType = false;
		if (Kind == EBattleAbilityKind::EffectSpore)
		{
			const FBattleSpeciesFormDefinition* Species =
				State.Catalog.FindSpeciesForm(Attacker->SpeciesFormId);
			if (Species == nullptr)
			{
				return false;
			}
			bAttackerGrassType =
				FBattleEffectiveTypes::Resolve(*Species, *Attacker).Has(EPokemonType::Grass);
		}
		const bool bEligible = Kind == EBattleAbilityKind::Static
			? FBattleAbilityRules::ShouldStaticDraw(Facts)
			: Kind == EBattleAbilityKind::PoisonPoint
				? FBattleAbilityRules::ShouldPoisonPointDraw(Facts)
				: Kind == EBattleAbilityKind::FlameBody
					? FBattleAbilityRules::ShouldFlameBodyDraw(Facts)
					: Kind == EBattleAbilityKind::EffectSpore
						&& FBattleAbilityRules::ShouldEffectSporeDraw(
							Facts, bAttackerGrassType);
		if (!bEligible)
		{
			return TryApplyHitReactionAbility(Move, Target, bReachedHolder, HitIndex)
				&& TryApplyHitStatReaction(Move, Target, bReachedHolder, HitIndex)
				&& TryApplyPoisonTouch(Move, Target, bReachedHolder, HitIndex);
		}

		FBattleBattlerTarget AttackerTargetFacts;
		AttackerTargetFacts.BattlerId = Attacker->BattlerId;
		AttackerTargetFacts.ActiveSlotId = AttackerActive->ActiveSlotId;
		FBattleResolvedTarget AttackerTarget;
		FBattleEventTarget EventTarget;
		if (ExecutionResult == nullptr
			|| !FBattleResolvedTarget::TryCreateBattler(
				AttackerTargetFacts, AttackerTarget)
			|| !TryBuildEventTarget(AttackerTarget, EventTarget))
		{
			return false;
		}
		FBattleEventSource Source;
		Source.TrainerId = Holder->TrainerId;
		Source.BattlerId = Holder->BattlerId;
		Source.ActiveSlotId = HolderActive->ActiveSlotId;
		Source.DefinitionId = Holder->AbilityId.GetDefinitionId();
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		const TCHAR* Purpose = Kind == EBattleAbilityKind::Static
			? TEXT("Rule.Ability.Static.Contact")
			: Kind == EBattleAbilityKind::PoisonPoint
				? TEXT("Rule.Ability.PoisonPoint.Contact")
				: Kind == EBattleAbilityKind::FlameBody
					? TEXT("Rule.Ability.FlameBody.Contact")
					: TEXT("Rule.Ability.EffectSpore.Contact");
		if (!FDefinitionId::TryCreate(FName(Purpose), RandomContext.RulePurpose))
		{
			return false;
		}
		FBattleRandomDraw Draw;
		if (!Random.TryDrawUniform(0, 99, RandomContext, Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return false;
		}
		FConditionId StatusId;
		if (Kind == EBattleAbilityKind::EffectSpore)
		{
			if (!FBattleAbilityRules::TryGetEffectSporeStatus(Draw.Result, StatusId))
			{
				return false;
			}
		}
		else if (Draw.Result < FBattleAbilityRules::GetHitReactionChancePercent())
		{
			StatusId = Kind == EBattleAbilityKind::Static
				? FBattleMajorStatusRules::GetParalysisId()
				: Kind == EBattleAbilityKind::FlameBody
					? FBattleMajorStatusRules::GetBurnId()
					: FBattleMajorStatusRules::GetPoisonId();
		}
		FBattleEffectExecutionEvent& DrawEvent =
			ExecutionResult->Events.AddDefaulted_GetRef();
		DrawEvent.Type = EBattleEventType::RandomCheck;
		DrawEvent.Cause = EBattleEventCause::Rule;
		DrawEvent.Outcome = StatusId.IsValid()
			? EBattleEffectExecutionOutcome::Applied
			: EBattleEffectExecutionOutcome::ChanceFailed;
		DrawEvent.SourceOverride = Source;
		DrawEvent.Targets.Add(EventTarget);
		DrawEvent.NumericBefore = static_cast<int64>(Draw.InclusiveMinimum);
		DrawEvent.NumericAfter = static_cast<int64>(Draw.Result);
		DrawEvent.NumericDelta = static_cast<int64>(Draw.InclusiveMaximum);
		DrawEvent.HitIndex = HitIndex;
		DrawEvent.HitCount = static_cast<uint16>(1);
		if (!StatusId.IsValid())
		{
			return TryApplyPoisonTouch(Move, Target, bReachedHolder, HitIndex);
		}
		// A type that blocks the status stays silent; the battle text would otherwise report the
		// attacking move as having no effect.
		return TryInflictStatusByAbility(
				*Holder, AttackerTarget, StatusId,
				EBattleTriggerPhase::AfterDamage, EBattleAbilityItemHookPoint::AfterDamage,
				HitIndex)
			&& TryApplyPoisonTouch(Move, Target, bReachedHolder, HitIndex);
	}

	bool FStateExecutionContext::TryApplyPoisonTouch(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		const bool bReachedTarget,
		const uint16 HitIndex)
	{
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		const FBattleBattlerState* Defender = FindBattler(Target.GetBattler().BattlerId);
		if (User == nullptr || Defender == nullptr)
		{
			return false;
		}
		FBattleAbilityContactFacts Facts;
		Facts.AbilityId = User->AbilityId;
		Facts.bReachedHolder = bReachedTarget;
		Facts.bDamagingContact = EnumHasAllFlags(Move.Flags, EBattleMoveFlags::MakesContact);
		Facts.bSuppressed = User->bAbilitySuppressed;
		if (!FBattleAbilityRules::ShouldPoisonTouchDraw(
				Facts, Defender->CurrentHP > 0 && !Defender->bFainted,
				Defender->AbilityId == FBattleAbilityRules::GetShieldDustId()
					&& !Defender->bAbilitySuppressed))
		{
			return true;
		}
		bool bPassed = false;
		if (!TryDrawHitReaction(
				*User, Target, TEXT("Rule.Ability.PoisonTouch.Contact"), HitIndex, bPassed))
		{
			return false;
		}
		return !bPassed || TryInflictStatusByAbility(
			*User, Target, FBattleMajorStatusRules::GetPoisonId(),
			EBattleTriggerPhase::AfterDamage, EBattleAbilityItemHookPoint::AfterDamage,
			HitIndex);
	}
}

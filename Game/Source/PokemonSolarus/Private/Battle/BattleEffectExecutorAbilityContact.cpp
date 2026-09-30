#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"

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
		FBattleAbilityContactFacts Facts;
		Facts.AbilityId = Holder->AbilityId;
		Facts.bReachedHolder = !bAffectsSubstitute && ActualRemoved > 0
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
			bAttackerGrassType = Species->PrimaryType == EPokemonType::Grass
				|| Species->SecondaryType == EPokemonType::Grass;
		}
		const bool bEligible = Kind == EBattleAbilityKind::Static
			? FBattleAbilityRules::ShouldStaticDraw(Facts)
			: Kind == EBattleAbilityKind::PoisonPoint
				? FBattleAbilityRules::ShouldPoisonPointDraw(Facts)
				: Kind == EBattleAbilityKind::EffectSpore
					&& FBattleAbilityRules::ShouldEffectSporeDraw(
						Facts, bAttackerGrassType);
		if (!bEligible)
		{
			return true;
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
		else if (Draw.Result < 30)
		{
			StatusId = Kind == EBattleAbilityKind::Static
				? FBattleMajorStatusRules::GetParalysisId()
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
			return true;
		}
		EBattleEffectExecutionOutcome Eligibility = EBattleEffectExecutionOutcome::Invalid;
		if (!TryEvaluateMajorStatusEligibility(
				StatusId, AttackerTarget,
				HolderActive->ActiveSlotId.GetSide(), false, false, Eligibility))
		{
			return false;
		}
		if (Eligibility != EBattleEffectExecutionOutcome::Applied)
		{
			FBattleEffectExecutionEvent& Prevented =
				ExecutionResult->Events.AddDefaulted_GetRef();
			Prevented.Type = Eligibility == EBattleEffectExecutionOutcome::Immune
				? EBattleEventType::Immunity : EBattleEventType::EffectPrevented;
			Prevented.Cause = EBattleEventCause::Rule;
			Prevented.Outcome = Eligibility;
			Prevented.SourceOverride = Source;
			Prevented.Targets.Add(EventTarget);
			if (Prevented.Type == EBattleEventType::EffectPrevented)
			{
				Prevented.AffectedConditionId = StatusId;
			}
			Prevented.HitIndex = HitIndex;
			Prevented.HitCount = static_cast<uint16>(1);
			return true;
		}
		FBattleMoveEffectDescriptor StatusEffect;
		StatusEffect.Kind = EBattleMoveEffectKind::ApplyCondition;
		StatusEffect.ConditionId = StatusId;
		bool bPreventedByAbility = false;
		if (!TryPreventStatusAbilityEffect(
				StatusEffect, AttackerTarget, true, bPreventedByAbility))
		{
			return false;
		}
		if (bPreventedByAbility)
		{
			FBattleEventSource AbilitySource;
			AbilitySource.TrainerId = Attacker->TrainerId;
			AbilitySource.BattlerId = Attacker->BattlerId;
			AbilitySource.ActiveSlotId = AttackerActive->ActiveSlotId;
			AbilitySource.DefinitionId = Attacker->AbilityId.GetDefinitionId();
			FBattleEffectExecutionEvent& Prevented =
				ExecutionResult->Events.AddDefaulted_GetRef();
			Prevented.Type = EBattleEventType::EffectPrevented;
			Prevented.Cause = EBattleEventCause::Rule;
			Prevented.Outcome = EBattleEffectExecutionOutcome::Prevented;
			Prevented.SourceOverride = AbilitySource;
			Prevented.Targets.Add(EventTarget);
			Prevented.AffectedConditionId = StatusId;
			Prevented.HitIndex = HitIndex;
			Prevented.HitCount = static_cast<uint16>(1);
			return true;
		}
		const FBattleEffectHookResult AppliedStatus =
			ApplyCondition(StatusEffect, AttackerTarget);
		if (AppliedStatus.Outcome != EBattleEffectExecutionOutcome::Applied
			|| !AppliedStatus.bStateMutated)
		{
			return false;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		if (!TryGetAbilityEffectRequest(*Holder,
				EBattleTriggerPhase::AfterDamage,
				EBattleAbilityItemHookPoint::AfterDamage, AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, *Holder))
		{
			return false;
		}
		FBattleEffectExecutionEvent& StatusEvent =
			ExecutionResult->Events.AddDefaulted_GetRef();
		StatusEvent.Type = EBattleEventType::StatusChanged;
		StatusEvent.Cause = EBattleEventCause::Rule;
		StatusEvent.Outcome = EBattleEffectExecutionOutcome::Applied;
		StatusEvent.SourceOverride = Source;
		StatusEvent.Targets.Add(EventTarget);
		StatusEvent.AffectedConditionId = StatusId;
		StatusEvent.NumericBefore = 0;
		StatusEvent.NumericAfter = 1;
		StatusEvent.NumericDelta = 1;
		StatusEvent.HitIndex = HitIndex;
		StatusEvent.HitCount = static_cast<uint16>(1);
		if (Kind != EBattleAbilityKind::Static)
		{
			RunImmediateUpdate(AttackerTarget);
			return IsRuntimeValid();
		}
		return true;
	}
}

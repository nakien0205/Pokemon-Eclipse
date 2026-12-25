#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "BattleDamageRuleFlags.h"

// Executor seams for Gen VII defender abilities that change the damage their holder takes:
// Battle Armor and Shell Armor block critical hits, Sturdy survives a full-HP knockout,
// and Dry Skin (Fire power), Marvel Scale (Defense), and Multiscale (final damage) add
// their modifiers to the damage input. The pure rules live in BattleAbilityDamageTaken.cpp
// and BattleAbilityTypeAbsorb.cpp.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryIsCriticalBlockedByAbility(
		const FBattleResolvedTarget& Target,
		bool& bOutBlocked) const
	{
		bOutBlocked = false;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return true;
		}
		const FBattleBattlerState* Defender = FindBattler(Target.GetBattler().BattlerId);
		if (Defender == nullptr)
		{
			return false;
		}
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(Defender->AbilityId);
		if (Kind != EBattleAbilityKind::BattleArmor && Kind != EBattleAbilityKind::ShellArmor)
		{
			return true;
		}
		bool bIgnored = false;
		if (!TryIsAbilityHookIgnoredForMove(*Defender, EBattleTriggerPhase::BeforeHit,
				EBattleAbilityItemHookPoint::EffectApplication, bIgnored))
		{
			return false;
		}
		bOutBlocked = FBattleAbilityRules::ShouldBlockCriticalHit(
			Defender->AbilityId, Defender->bAbilitySuppressed, bIgnored);
		return true;
	}

	bool FStateExecutionContext::TryApplySturdyFaintPrevention(
		FBattleBattlerState& Battler,
		int32& InOutDamage)
	{
		if (Battler.AbilityId != FBattleAbilityRules::GetSturdyId())
		{
			return true;
		}
		bool bIgnored = false;
		if (!TryIsAbilityHookIgnoredForMove(Battler, EBattleTriggerPhase::BeforeDamage,
				EBattleAbilityItemHookPoint::FaintPrevention, bIgnored))
		{
			return false;
		}
		if (!FBattleAbilityRules::ShouldSturdyPreventKnockout(
				Battler.AbilityId, Battler.bAbilitySuppressed, bIgnored,
				bApplyingDirectMoveDamageHit && Battler.BattlerId != Request.UserBattlerId,
				Battler.CurrentHP, Battler.PermanentStats.MaxHP, InOutDamage))
		{
			return true;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		if (!TryGetAbilityEffectRequest(Battler, EBattleTriggerPhase::BeforeDamage,
				EBattleAbilityItemHookPoint::FaintPrevention, AbilityRequest)
			|| !TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, Battler))
		{
			return false;
		}
		InOutDamage = Battler.CurrentHP - 1;
		return true;
	}

	bool FStateExecutionContext::TryAppendDefenderDamageTakenModifiers(
		const FBattleMoveDefinition& Move,
		const FBattleBattlerState& Defender,
		const bool bActualDamageBuild,
		FBattleFinalDamageInput& InOutInput)
	{
		const EBattleAbilityKind Kind = FBattleAbilityRules::GetKind(Defender.AbilityId);
		EBattleAbilityItemHookPoint HookPoint = EBattleAbilityItemHookPoint::Invalid;
		switch (Kind)
		{
		case EBattleAbilityKind::DrySkin: HookPoint = EBattleAbilityItemHookPoint::Power; break;
		case EBattleAbilityKind::MarvelScale: HookPoint = EBattleAbilityItemHookPoint::DefensiveStat; break;
		case EBattleAbilityKind::Multiscale: HookPoint = EBattleAbilityItemHookPoint::FinalDamage; break;
		default: return true;
		}
		if (Defender.BattlerId == Request.UserBattlerId
			|| EnumHasAllFlags(Move.Flags, EBattleMoveFlags::TypelessDamage))
		{
			return true;
		}
		bool bIgnored = false;
		if (!TryIsAbilityHookIgnoredForMove(Defender, EBattleTriggerPhase::BeforeDamage,
				HookPoint, bIgnored))
		{
			return false;
		}
		const bool bSuppressed = Defender.bAbilitySuppressed;
		int32 ModifierQ12 = FBattleAbilityRules::GetNeutralModifierQ12();
		TArray<FBattleDamageModifier>* Modifiers = nullptr;
		if (Kind == EBattleAbilityKind::DrySkin)
		{
			ModifierQ12 = FBattleAbilityRules::GetDrySkinFirePowerModifierQ12(
				Defender.AbilityId, Move.Type, bSuppressed, bIgnored);
			Modifiers = &InOutInput.PowerModifiers;
		}
		else if (Kind == EBattleAbilityKind::MarvelScale)
		{
			ModifierQ12 = FBattleAbilityRules::GetMarvelScaleDefenseModifierQ12(
				Defender.AbilityId, bSuppressed, bIgnored, Defender.MajorStatusId,
				BattleDamageRuleFlags::GetDefendingCategory(Move));
			Modifiers = &InOutInput.DefensiveStatModifiers;
		}
		else
		{
			ModifierQ12 = FBattleAbilityRules::GetMultiscaleModifierQ12(
				Defender.AbilityId, bSuppressed, bIgnored,
				Defender.CurrentHP, Defender.PermanentStats.MaxHP);
			Modifiers = &InOutInput.FinalModifiers;
		}
		if (ModifierQ12 == FBattleAbilityRules::GetNeutralModifierQ12())
		{
			return true;
		}
		Modifiers->Add({Defender.AbilityId.GetDefinitionId(), ModifierQ12, false});
		if (!bActualDamageBuild)
		{
			return true;
		}
		FBattleAbilityItemEffectRequest AbilityRequest;
		return TryGetAbilityEffectRequest(Defender, EBattleTriggerPhase::BeforeDamage,
				HookPoint, AbilityRequest)
			&& TryRecordAbilityActivation(AbilityRequest,
				EBattleAbilityItemActivationOutcome::Applied, Defender);
	}
}

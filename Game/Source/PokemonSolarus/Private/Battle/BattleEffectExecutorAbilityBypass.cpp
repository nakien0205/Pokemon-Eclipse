#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleStatStages.h"

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::MoveInfiltrates(const FBattleMoveDefinition& Move) const
	{
		if (EnumHasAllFlags(Move.Flags, EBattleMoveFlags::BypassesSideProtection))
		{
			return true;
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		return User != nullptr
			&& FBattleAbilityRules::ShouldInfiltratorBypass(User->AbilityId, User->bAbilitySuppressed);
	}

	bool FStateExecutionContext::MoveBypassesSubstitute(
		const FBattleMoveDefinition& Move,
		const FBattleMoveEffectDescriptor* Effect) const
	{
		if (EnumHasAllFlags(Move.Flags, EBattleMoveFlags::BypassesSubstitute)
			|| (Effect != nullptr
				&& EnumHasAllFlags(Effect->Flags, EBattleMoveEffectFlags::BypassesSubstitute)))
		{
			return true;
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		return User != nullptr
			&& FBattleAbilityRules::ShouldInfiltratorBypass(User->AbilityId, User->bAbilitySuppressed);
	}

	bool FStateExecutionContext::TryApplyUnawareStages(
		const FBattleBattlerState& User,
		const FBattleBattlerState& Target,
		FBattleStatStages& InOutAttackerStages,
		FBattleStatStages& InOutDefenderStages) const
	{
		if (FBattleAbilityRules::ShouldUnawareIgnoreStages(
				User.AbilityId, User.bAbilitySuppressed, false))
		{
			InOutDefenderStages = FBattleStatStages();
		}
		if (FBattleAbilityRules::GetKind(Target.AbilityId) != EBattleAbilityKind::Unaware)
		{
			return true;
		}
		// The defending holder's hook is breakable; its phase is the damage checkpoint.
		bool bIgnored = false;
		if (!TryIsDefenderAbilityHookIgnored(User, Target, EBattleTriggerPhase::BeforeDamage,
				EBattleAbilityItemHookPoint::OffensiveStat, bIgnored))
		{
			return false;
		}
		if (FBattleAbilityRules::ShouldUnawareIgnoreStages(
				Target.AbilityId, Target.bAbilitySuppressed, bIgnored))
		{
			InOutAttackerStages = FBattleStatStages();
		}
		return true;
	}

	bool FStateExecutionContext::TryGetMoveEffectivenessForUser(
		const FBattleMoveDefinition& Move,
		const FBattleBattlerState& User,
		const FBattleSpeciesFormDefinition& TargetSpecies,
		FBattleTypeEffectiveness& OutEffectiveness) const
	{
		EPokemonType PrimaryType = TargetSpecies.PrimaryType;
		EPokemonType SecondaryType = TargetSpecies.SecondaryType;
		if (FBattleAbilityRules::ShouldScrappyHitGhost(
				User.AbilityId, User.bAbilitySuppressed, Move.Type))
		{
			// Scrappy: the Ghost type no longer blocks Normal and Fighting moves.
			if (SecondaryType == EPokemonType::Ghost)
			{
				SecondaryType = EPokemonType::Invalid;
			}
			if (PrimaryType == EPokemonType::Ghost)
			{
				PrimaryType = SecondaryType;
				SecondaryType = EPokemonType::Invalid;
			}
			if (PrimaryType == EPokemonType::Invalid)
			{
				OutEffectiveness = {1, 1};
				return true;
			}
		}
		return SecondaryType == EPokemonType::Invalid
			? State.Catalog.GetTypeChart().TryGetEffectiveness(
				Move.Type, PrimaryType, OutEffectiveness)
			: State.Catalog.GetTypeChart().TryGetDualEffectiveness(
				Move.Type, PrimaryType, SecondaryType, OutEffectiveness);
	}
}

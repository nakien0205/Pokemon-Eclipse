#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleStatStages.h"
#include "BattleEffectiveTypes.h"
#include "BattleForcedGrounding.h"
#include "BattleHitControl.h"
#include "BattleMoveEffectiveness.h"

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
		const FBattleBattlerState& Target,
		const FBattleEffectiveTypes& TargetTypes,
		FBattleTypeEffectiveness& OutEffectiveness) const
	{
		BattleMoveEffectiveness::FFacts Facts;
		Facts.PrimaryType = TargetTypes.PrimaryType;
		Facts.SecondaryType = TargetTypes.SecondaryType;
		Facts.bIgnoresGhostPart = FBattleAbilityRules::ShouldScrappyHitGhost(
			User.AbilityId, User.bAbilitySuppressed, Move.Type)
			|| BattleHitControl::IgnoresGhostImmunity(Target, Move.Type);
		Facts.bIgnoresDarkPart = BattleHitControl::IgnoresDarkImmunity(Target, Move.Type);
		Facts.bForcedToGround = BattleForcedGrounding::IsForcedToGround(Target, Field);
		return BattleMoveEffectiveness::TryResolve(
			State.Catalog.GetTypeChart(), Move, Facts, OutEffectiveness);
	}
}

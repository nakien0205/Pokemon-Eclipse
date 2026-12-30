#include "BattleEffectExecutorContext.h"

#include "Battle/BattleMajorStatus.h"
#include "BattleDamageRuleFlags.h"
#include "BattleEffectiveTypes.h"
#include "BattleState.h"

// What the damage rule flags of BattleDamageRuleFlags mean for the battlers in this execution.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryIsImmuneByDamageRule(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		bool& bOutImmune) const
	{
		bOutImmune = false;
		const bool bNeedsSleep = BattleDamageRuleFlags::HasDamageFlag(
			Move, EBattleMoveEffectFlags::RequiresSleepingTarget);
		const bool bOwnTypeImmune = BattleDamageRuleFlags::HasDamageFlag(
			Move, EBattleMoveEffectFlags::OneHitKnockOutFavorsOwnType);
		const bool bNeedsSharedType = BattleDamageRuleFlags::HasDamageFlag(
			Move, EBattleMoveEffectFlags::RequiresSharedTypeWithUser);
		if (!bNeedsSleep && !bOwnTypeImmune && !bNeedsSharedType)
		{
			return true;
		}
		const FBattleBattlerState* Battler = Target.GetKind() == EBattleResolvedTargetKind::Battler
			? FindBattler(Target.GetBattler().BattlerId) : nullptr;
		const FBattleSpeciesFormDefinition* Species = Battler != nullptr
			? State.Catalog.FindSpeciesForm(Battler->SpeciesFormId) : nullptr;
		if (Species == nullptr)
		{
			return false;
		}
		const FBattleEffectiveTypes TargetTypes = FBattleEffectiveTypes::Resolve(*Species, *Battler);
		bool bNoSharedType = false;
		if (bNeedsSharedType)
		{
			const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
			const FBattleSpeciesFormDefinition* UserSpecies = User != nullptr
				? State.Catalog.FindSpeciesForm(User->SpeciesFormId) : nullptr;
			if (UserSpecies == nullptr)
			{
				return false;
			}
			bNoSharedType = !FBattleEffectiveTypes::Resolve(*UserSpecies, *User).SharesAnyTypeWith(TargetTypes);
		}
		bOutImmune = (bNeedsSleep && Battler->MajorStatusId != FBattleMajorStatusRules::GetSleepId())
			|| (bOwnTypeImmune && TargetTypes.Has(Move.Type))
			|| bNoSharedType;
		return true;
	}

	bool FStateExecutionContext::TryAdjustOneHitKnockOutAccuracy(
		const FBattleMoveDefinition& Move,
		const FBattleBattlerState& User,
		int32& InOutAccuracy) const
	{
		if (!BattleDamageRuleFlags::HasDamageFlag(
				Move, EBattleMoveEffectFlags::OneHitKnockOutFavorsOwnType))
		{
			return true;
		}
		const FBattleSpeciesFormDefinition* Species = State.Catalog.FindSpeciesForm(User.SpeciesFormId);
		if (Species == nullptr)
		{
			return false;
		}
		if (!FBattleEffectiveTypes::Resolve(*Species, User).Has(Move.Type))
		{
			InOutAccuracy = BattleDamageRuleFlags::OtherTypeOneHitKnockOutAccuracy;
		}
		return true;
	}

	void FStateExecutionContext::CapDamageToLeaveOneHP(
		const FBattleBattlerState& Battler,
		int32& InOutDamage) const
	{
		if (bApplyingDirectMoveDamageHit
			&& BattleDamageRuleFlags::HasDamageFlag(
				*Request.Move, EBattleMoveEffectFlags::LeavesTargetAtOneHP))
		{
			InOutDamage = FMath::Min(InOutDamage, FMath::Max(0, Battler.CurrentHP - 1));
		}
	}

	bool FStateExecutionContext::DidHitReachHolder(
		const int64 ActualRemoved,
		const bool bAffectsSubstitute) const
	{
		return !bAffectsSubstitute
			&& (ActualRemoved > 0
				|| BattleDamageRuleFlags::HasDamageFlag(
					*Request.Move, EBattleMoveEffectFlags::LeavesTargetAtOneHP));
	}

	bool FStateExecutionContext::DidMoveFaintTargetWithOpponentLeft() const
	{
		bool bTargetFainted = false;
		for (const FBattleResolvedTarget& Target : Request.Targets)
		{
			const FBattleBattlerState* Battler = Target.GetKind() == EBattleResolvedTargetKind::Battler
				&& Target.GetBattler().BattlerId != Request.UserBattlerId
				? FindBattler(Target.GetBattler().BattlerId) : nullptr;
			bTargetFainted |= Battler != nullptr && (Battler->bFainted || Battler->CurrentHP <= 0);
		}
		return bTargetFainted && Battlers.ContainsByPredicate(
			[this](const FBattleBattlerState& Battler)
			{
				const FBattleTrainerState* Trainer = State.FindTrainer(Battler.TrainerId);
				return Trainer != nullptr && Trainer->Side != Request.UserSlotId.GetSide()
					&& Battler.CurrentHP > 0 && !Battler.bEgg && !Battler.bFainted
					&& !Battler.bCaptured && !Battler.bRemoved;
			});
	}
}

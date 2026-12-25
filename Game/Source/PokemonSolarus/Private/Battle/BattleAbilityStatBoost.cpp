#include "Battle/BattleAbility.h"
#include "Battle/BattleStatStages.h"

// Gen VII abilities that change the holder's own stat stages after a hit, a flinch, a
// knockout, or an entry. The caller applies the changes and their -6 to +6 limits.

void FBattleAbilityRules::GetHitStatReaction(
	const FAbilityId& AbilityId, const bool bSuppressed, const EPokemonType MoveType,
	const EBattleMoveCategory MoveCategory, TArray<FBattleAbilityStatChange>& OutChanges)
{
	OutChanges.Reset();
	if (bSuppressed)
	{
		return;
	}
	switch (GetKind(AbilityId))
	{
	case EBattleAbilityKind::Justified:
		if (MoveType == EPokemonType::Dark)
		{
			OutChanges.Add({EBattleStat::Attack, 1});
		}
		break;
	case EBattleAbilityKind::Rattled:
		if (MoveType == EPokemonType::Bug || MoveType == EPokemonType::Dark
			|| MoveType == EPokemonType::Ghost)
		{
			OutChanges.Add({EBattleStat::Speed, 1});
		}
		break;
	case EBattleAbilityKind::WeakArmor:
		if (MoveCategory == EBattleMoveCategory::Physical)
		{
			OutChanges.Add({EBattleStat::Defense, -1});
			OutChanges.Add({EBattleStat::Speed, 2});
		}
		break;
	default:
		break;
	}
}

bool FBattleAbilityRules::ShouldSteadfastRaiseSpeed(
	const FAbilityId& AbilityId, const bool bSuppressed, const bool bFlinchStoppedAction)
{
	return AbilityId == GetSteadfastId() && !bSuppressed && bFlinchStoppedAction;
}

int32 FBattleAbilityRules::GetMoxieAttackDelta(
	const FAbilityId& AbilityId, const bool bSuppressed, const int32 KnockoutCount)
{
	return AbilityId == GetMoxieId() && !bSuppressed ? FMath::Max(0, KnockoutCount) : 0;
}

bool FBattleAbilityRules::TryGetDownloadBoost(
	const FAbilityId& AbilityId, const bool bSuppressed, const int64 TotalDefense,
	const int64 TotalSpecialDefense, FBattleAbilityStatChange& OutChange)
{
	OutChange = FBattleAbilityStatChange();
	if (AbilityId != GetDownloadId() || bSuppressed
		|| TotalDefense <= 0 || TotalSpecialDefense <= 0)
	{
		return false;
	}
	OutChange.Stat = TotalDefense >= TotalSpecialDefense
		? EBattleStat::SpecialAttack : EBattleStat::Attack;
	OutChange.Delta = 1;
	return true;
}

#include "Battle/BattleAbility.h"
#include "Battle/BattleStatStages.h"

bool FBattleAbilityRules::TryGetCompetitiveSpecialAttackDelta(
	const FAbilityId& AbilityId, const int32 AppliedDrop,
	const int32 CurrentSpecialAttackStage, const bool bOpponentSource,
	const bool bSuppressed, int32& OutDelta)
{
	OutDelta = 0;
	if (CurrentSpecialAttackStage < -6 || CurrentSpecialAttackStage > 6)
	{
		return false;
	}
	if (AbilityId == GetCompetitiveId() && AppliedDrop < 0
		&& bOpponentSource && !bSuppressed)
	{
		OutDelta = FMath::Min(2, 6 - CurrentSpecialAttackStage);
	}
	return true;
}

bool FBattleAbilityRules::TryGetDefiantAttackDelta(
	const FAbilityId& AbilityId, const int32 AppliedDrop,
	const int32 CurrentAttackStage, const bool bOpponentSource,
	const bool bSuppressed, int32& OutDelta)
{
	OutDelta = 0;
	if (CurrentAttackStage < -6 || CurrentAttackStage > 6)
	{
		return false;
	}
	if (AbilityId == GetDefiantId() && AppliedDrop < 0
		&& bOpponentSource && !bSuppressed)
	{
		OutDelta = FMath::Min(2, 6 - CurrentAttackStage);
	}
	return true;
}

bool FBattleAbilityRules::TryGetStatDropReaction(
	const FAbilityId& AbilityId, const int32 AppliedDrop, const FBattleStatStages& Stages,
	const bool bOpponentSource, const bool bSuppressed, FBattleAbilityStatChange& OutChange)
{
	OutChange = FBattleAbilityStatChange();
	const bool bDefiant = AbilityId == GetDefiantId();
	OutChange.Stat = bDefiant ? EBattleStat::Attack : EBattleStat::SpecialAttack;
	int32 Stage = 0;
	return Stages.TryGetStage(OutChange.Stat, Stage)
		&& (bDefiant
			? TryGetDefiantAttackDelta(
				AbilityId, AppliedDrop, Stage, bOpponentSource, bSuppressed, OutChange.Delta)
			: TryGetCompetitiveSpecialAttackDelta(
				AbilityId, AppliedDrop, Stage, bOpponentSource, bSuppressed, OutChange.Delta));
}

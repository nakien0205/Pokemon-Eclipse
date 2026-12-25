#include "BattleRollout.h"

#include "BattleState.h"

namespace BattleRolloutPrivate
{
	FConditionId MakeConditionId(const TCHAR* Name)
	{
		FConditionId Result;
		const bool bCreated = FConditionId::TryCreate(FName(Name), Result);
		check(bCreated);
		return Result;
	}

	const FBattleConditionState* FindVolatile(const FBattleBattlerState& Battler, const FConditionId& Id)
	{
		return Battler.Volatiles.FindByPredicate(
			[&Id](const FBattleConditionState& Condition) { return Condition.ConditionId == Id; });
	}
}

FConditionId FBattleRolloutRules::GetConditionId()
{
	return BattleRolloutPrivate::MakeConditionId(TEXT("Condition.Rollout"));
}

FConditionId FBattleRolloutRules::GetDefenseCurlId()
{
	return BattleRolloutPrivate::MakeConditionId(TEXT("Condition.DefenseCurl"));
}

FBattleRolloutUseResult FBattleRolloutRules::ResolveUse(
	const TOptional<int32> RemainingLockedTurns,
	const bool bConnected)
{
	FBattleRolloutUseResult Result;
	const int32 Remaining = RemainingLockedTurns.Get(TotalTurns) - 1;
	if (bConnected && Remaining > 0)
	{
		Result.bHoldLock = true;
		Result.RemainingLockedTurns = Remaining;
	}
	return Result;
}

int32 FBattleRolloutRules::GetTurnsHit(const FBattleBattlerState& Battler)
{
	const FBattleConditionState* Lock = BattleRolloutPrivate::FindVolatile(Battler, GetConditionId());
	return Lock == nullptr
		? 0
		: FMath::Clamp(TotalTurns - Lock->RemainingTurns.Get(TotalTurns), 0, TotalTurns - 1);
}

bool FBattleRolloutRules::HasDefenseCurled(const FBattleBattlerState& Battler)
{
	return BattleRolloutPrivate::FindVolatile(Battler, GetDefenseCurlId()) != nullptr;
}

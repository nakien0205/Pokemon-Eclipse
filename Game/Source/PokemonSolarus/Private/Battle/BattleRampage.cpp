#include "BattleRampage.h"

#include "Battle/BattleState.h"

namespace BattleRampagePrivate
{
	template <typename IdType>
	IdType MakeId(const TCHAR* Name)
	{
		IdType Result;
		const bool bCreated = IdType::TryCreate(FName(Name), Result);
		check(bCreated);
		return Result;
	}
}

FConditionId FBattleRampageRules::GetConditionId()
{
	return BattleRampagePrivate::MakeId<FConditionId>(TEXT("Condition.Rampage"));
}

FDefinitionId FBattleRampageRules::GetDurationPurpose()
{
	return BattleRampagePrivate::MakeId<FDefinitionId>(TEXT("Rule.Volatile.Rampage.Duration"));
}

bool FBattleRampageRules::TryRollLockedTurns(
	const FBattleRandomContext& BaseContext,
	IBattleRandom& Random,
	int32& OutLockedTurns,
	FBattleRandomDraw& OutDraw)
{
	OutLockedTurns = 0;
	OutDraw = FBattleRandomDraw();
	FBattleRandomContext Context = BaseContext;
	Context.RulePurpose = GetDurationPurpose();
	if (!Context.IsValid() || !Random.TryDrawUniform(2, 3, Context, OutDraw))
	{
		OutDraw = FBattleRandomDraw();
		return false;
	}
	// The first use is one of the rolled turns.
	OutLockedTurns = static_cast<int32>(OutDraw.Result) - 1;
	return true;
}

FBattleRampageUseResult FBattleRampageRules::ResolveLockedTurn(
	const int32 RemainingLockedTurns,
	const bool bConnected)
{
	FBattleRampageUseResult Result;
	if (RemainingLockedTurns <= 1)
	{
		Result.bConfuseUser = true;
		return Result;
	}
	if (bConnected)
	{
		Result.bHoldLock = true;
		Result.RemainingLockedTurns = RemainingLockedTurns - 1;
	}
	return Result;
}

bool FBattleRampageRules::TryGetLockedMove(
	const FBattleBattlerState& Battler,
	FMoveId& OutMoveId)
{
	OutMoveId = FMoveId();
	const FConditionId RampageId = GetConditionId();
	const bool bLocked = Battler.Volatiles.ContainsByPredicate(
		[&RampageId](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == RampageId;
		});
	if (!bLocked || !Battler.LastMoveId.IsValid())
	{
		return false;
	}
	OutMoveId = Battler.LastMoveId;
	return true;
}

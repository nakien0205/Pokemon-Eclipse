#include "BattleTypeLoss.h"

#include "Battle/BattleState.h"
#include "BattleEffectiveTypes.h"

FConditionId BattleTypeLoss::GetBurnedUpId()
{
	FConditionId Id;
	const bool bCreated = FConditionId::TryCreate(FName(TEXT("Condition.BurnedUp")), Id);
	check(bCreated);
	return Id;
}

FMoveId BattleTypeLoss::GetBurnUpMoveId()
{
	FMoveId Id;
	const bool bCreated = FMoveId::TryCreate(FName(TEXT("Move.BurnUp")), Id);
	check(bCreated);
	return Id;
}

bool BattleTypeLoss::HasBurnedUp(const FBattleBattlerState& Battler)
{
	const FConditionId BurnedUpId = GetBurnedUpId();
	return Battler.Volatiles.ContainsByPredicate(
		[&BurnedUpId](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == BurnedUpId;
		});
}

bool BattleTypeLoss::LosesMoveType(const FBattleMoveDefinition& Move)
{
	return Move.Effects.ContainsByPredicate(
		[](const FBattleMoveEffectDescriptor& Effect)
		{
			return Effect.Kind == EBattleMoveEffectKind::UserLosesMoveType;
		});
}

bool BattleTypeLoss::CanUse(
	const FBattleMoveDefinition& Move,
	const FBattleEffectiveTypes& UserTypes)
{
	return !LosesMoveType(Move) || UserTypes.Has(Move.Type);
}

void BattleTypeLoss::CopyMarker(
	const FBattleBattlerState& Target,
	uint64& NextConditionCreationOrdinal,
	FBattleBattlerState& User)
{
	const FConditionId BurnedUpId = GetBurnedUpId();
	if (!HasBurnedUp(Target))
	{
		User.Volatiles.RemoveAll([&BurnedUpId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == BurnedUpId;
			});
	}
	else if (!HasBurnedUp(User))
	{
		FBattleConditionState Marker;
		Marker.ConditionId = BurnedUpId;
		Marker.CreationOrdinal = NextConditionCreationOrdinal++;
		Marker.SourceBattlerId = User.BattlerId;
		User.Volatiles.Add(MoveTemp(Marker));
	}
}

void BattleTypeLoss::ClearMarker(FBattleBattlerState& Battler)
{
	const FConditionId BurnedUpId = GetBurnedUpId();
	Battler.Volatiles.RemoveAll([&BurnedUpId](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == BurnedUpId;
		});
}

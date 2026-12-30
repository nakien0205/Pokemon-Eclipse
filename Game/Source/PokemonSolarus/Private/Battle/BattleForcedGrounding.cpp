#include "BattleForcedGrounding.h"

#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleState.h"
#include "BattleIngrain.h"

FConditionId BattleForcedGrounding::GetSmackDownId()
{
	FConditionId Id;
	const bool bCreated = FConditionId::TryCreate(FName(TEXT("Condition.SmackDown")), Id);
	check(bCreated);
	return Id;
}

bool BattleForcedGrounding::IsSmackedDown(const FBattleBattlerState& Battler)
{
	const FConditionId SmackDownId = GetSmackDownId();
	return Battler.Volatiles.ContainsByPredicate(
		[&SmackDownId](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == SmackDownId;
		});
}

bool BattleForcedGrounding::IsGravityActive(const FBattleFieldState& Field)
{
	const FConditionId GravityId = FBattleFieldSideConditionRules::GetGravityId();
	return Field.Effects.ContainsByPredicate(
		[&GravityId](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == GravityId;
		});
}

bool BattleForcedGrounding::IsForcedToGround(
	const FBattleBattlerState& Battler,
	const FBattleFieldState& Field)
{
	return IsSmackedDown(Battler) || BattleIngrain::IsRooted(Battler) || IsGravityActive(Field);
}

#include "BattleGuardsAndStates.h"

#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

namespace BattleGuardsAndStatesPrivate
{
	template <typename IdType>
	IdType MakeId(const TCHAR* Name)
	{
		IdType Id;
		const bool bCreated = IdType::TryCreate(FName(Name), Id);
		check(bCreated);
		return Id;
	}

	bool HasCondition(const FBattleBattlerState& Battler, const FConditionId& ConditionId)
	{
		return Battler.Volatiles.ContainsByPredicate(
			[&ConditionId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == ConditionId;
			});
	}

	void RemoveCondition(FBattleBattlerState& Battler, const FConditionId& ConditionId)
	{
		Battler.Volatiles.RemoveAll(
			[&ConditionId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == ConditionId;
			});
	}
}

FConditionId BattleGuardsAndStates::GetRageId()
{
	return BattleGuardsAndStatesPrivate::MakeId<FConditionId>(TEXT("Condition.Rage"));
}

FConditionId BattleGuardsAndStates::GetDestinyBondId()
{
	return BattleGuardsAndStatesPrivate::MakeId<FConditionId>(TEXT("Condition.DestinyBond"));
}

FConditionId BattleGuardsAndStates::GetGrudgeId()
{
	return BattleGuardsAndStatesPrivate::MakeId<FConditionId>(TEXT("Condition.Grudge"));
}

FConditionId BattleGuardsAndStates::GetChargeId()
{
	return BattleGuardsAndStatesPrivate::MakeId<FConditionId>(TEXT("Condition.Charge"));
}

FMoveId BattleGuardsAndStates::GetChargeMoveId()
{
	return BattleGuardsAndStatesPrivate::MakeId<FMoveId>(TEXT("Move.Charge"));
}

FMoveId BattleGuardsAndStates::GetDestinyBondMoveId()
{
	return BattleGuardsAndStatesPrivate::MakeId<FMoveId>(TEXT("Move.DestinyBond"));
}

bool BattleGuardsAndStates::HasRage(const FBattleBattlerState& Battler)
{
	return BattleGuardsAndStatesPrivate::HasCondition(Battler, GetRageId());
}

bool BattleGuardsAndStates::HasDestinyBond(const FBattleBattlerState& Battler)
{
	return BattleGuardsAndStatesPrivate::HasCondition(Battler, GetDestinyBondId());
}

bool BattleGuardsAndStates::HasGrudge(const FBattleBattlerState& Battler)
{
	return BattleGuardsAndStatesPrivate::HasCondition(Battler, GetGrudgeId());
}

bool BattleGuardsAndStates::HasCharge(const FBattleBattlerState& Battler)
{
	return BattleGuardsAndStatesPrivate::HasCondition(Battler, GetChargeId());
}

bool BattleGuardsAndStates::HasEndure(const FBattleBattlerState& Battler)
{
	return BattleGuardsAndStatesPrivate::HasCondition(Battler, FBattleVolatileRules::GetEndureId());
}

bool BattleGuardsAndStates::HasLaserFocus(const FBattleBattlerState& Battler)
{
	return BattleGuardsAndStatesPrivate::HasCondition(Battler, FBattleVolatileRules::GetLaserFocusId());
}

bool BattleGuardsAndStates::IsRefreshableVolatile(const FConditionId& ConditionId)
{
	return ConditionId == FBattleVolatileRules::GetLaserFocusId()
		|| ConditionId == GetChargeId();
}

bool BattleGuardsAndStates::IsConsecutiveFailingVolatile(const FConditionId& ConditionId)
{
	return ConditionId == GetDestinyBondId();
}

bool BattleGuardsAndStates::IsGuardSideCondition(const FConditionId& ConditionId)
{
	return ConditionId == FBattleFieldSideConditionRules::GetQuickGuardId()
		|| ConditionId == FBattleFieldSideConditionRules::GetWideGuardId();
}

bool BattleGuardsAndStates::ShouldApplyChargePowerBoost(
	const FBattleBattlerState& User,
	const EPokemonType MoveType,
	const bool bTypelessOrStruggle)
{
	return !bTypelessOrStruggle
		&& MoveType == EPokemonType::Electric
		&& HasCharge(User);
}

bool BattleGuardsAndStates::ShouldEndurePreventKnockout(
	const bool bEndureActive,
	const bool bDirectMoveDamageHit,
	const int32 CurrentHP,
	const int32 IncomingDamage)
{
	return bEndureActive
		&& bDirectMoveDamageHit
		&& CurrentHP > 0
		&& IncomingDamage >= CurrentHP;
}

void BattleGuardsAndStates::ClearPreMoveVolatiles(FBattleBattlerState& Battler)
{
	BattleGuardsAndStatesPrivate::RemoveCondition(Battler, GetRageId());
	BattleGuardsAndStatesPrivate::RemoveCondition(Battler, GetGrudgeId());
}

void BattleGuardsAndStates::ClearAbortedMoveVolatiles(
	FBattleBattlerState& Battler,
	const FMoveId& MoveId)
{
	BattleGuardsAndStatesPrivate::RemoveCondition(Battler, GetDestinyBondId());
	if (MoveId != GetChargeMoveId())
	{
		BattleGuardsAndStatesPrivate::RemoveCondition(Battler, GetChargeId());
	}
}

void BattleGuardsAndStates::ClearRefusedActionVolatiles(TArray<FBattleConditionState>& Volatiles)
{
	Volatiles.RemoveAll(
		[](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == GetRageId()
				|| Condition.ConditionId == GetGrudgeId()
				|| Condition.ConditionId == GetDestinyBondId()
				|| Condition.ConditionId == GetChargeId();
		});
}

void BattleGuardsAndStates::ClearCommittedMoveVolatiles(
	FBattleBattlerState& Battler,
	const FMoveId& MoveId)
{
	if (MoveId != GetDestinyBondMoveId())
	{
		BattleGuardsAndStatesPrivate::RemoveCondition(Battler, GetDestinyBondId());
	}
}

void BattleGuardsAndStates::ClearPostMoveCharge(
	FBattleBattlerState& Battler,
	const FMoveId& MoveId)
{
	if (MoveId != GetChargeMoveId())
	{
		BattleGuardsAndStatesPrivate::RemoveCondition(Battler, GetChargeId());
	}
}

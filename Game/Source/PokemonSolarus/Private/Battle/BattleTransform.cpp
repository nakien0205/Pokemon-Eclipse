#include "Battle/BattleTransform.h"

#include "Battle/BattleVolatile.h"
#include "BattleTypeLoss.h"

namespace BattleTransformPrivate
{
	constexpr int32 MaximumCopiedPP = 5;

	const FBattleConditionState* FindVolatile(
		const FBattleBattlerState& Battler,
		const FConditionId& VolatileId)
	{
		return Battler.Volatiles.FindByPredicate(
			[&VolatileId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == VolatileId;
			});
	}

	/** The critical boost follows the target: gained when the target has it, lost when it does not. */
	void CopyFocusEnergy(
		const FBattleBattlerState& Target,
		uint64& NextConditionCreationOrdinal,
		FBattleBattlerState& User)
	{
		FConditionId FocusEnergyId;
		const bool bCreated = FConditionId::TryCreate(
			FName(TEXT("Condition.FocusEnergy")), FocusEnergyId);
		check(bCreated);
		const FBattleConditionState* TargetFocus = FindVolatile(Target, FocusEnergyId);
		if (TargetFocus == nullptr)
		{
			User.Volatiles.RemoveAll([&FocusEnergyId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == FocusEnergyId;
				});
		}
		else if (FindVolatile(User, FocusEnergyId) == nullptr)
		{
			FBattleConditionState Copied = *TargetFocus;
			Copied.CreationOrdinal = NextConditionCreationOrdinal++;
			Copied.SourceBattlerId = User.BattlerId;
			User.Volatiles.Add(MoveTemp(Copied));
		}
	}
}

FMoveId FBattleTransformRules::GetTransformMoveId()
{
	FMoveId MoveId;
	const bool bCreated = FMoveId::TryCreate(FName(TEXT("Move.Transform")), MoveId);
	check(bCreated);
	return MoveId;
}

bool FBattleTransformRules::CanTransform(
	const FBattleBattlerState& User,
	const FBattleBattlerState& Target)
{
	return User.BattlerId != Target.BattlerId
		&& !User.IsTransformed()
		&& !Target.IsTransformed()
		&& BattleTransformPrivate::FindVolatile(
			Target, FBattleVolatileRules::GetSubstituteId()) == nullptr;
}

int32 FBattleTransformRules::GetCopiedPP(const int32 BasePP)
{
	return FMath::Min(BasePP, BattleTransformPrivate::MaximumCopiedPP);
}

bool FBattleTransformRules::TryApplyForm(
	const FBattleDefinitionCatalog& Catalog,
	const FBattleBattlerState& Target,
	uint64& NextConditionCreationOrdinal,
	FBattleBattlerState& User)
{
	TArray<FBattleMoveSlotState> CopiedMoves;
	for (const FBattleMoveSlotState& Move : Target.Moves)
	{
		const FBattleMoveDefinition* Definition = Catalog.FindMove(Move.MoveId);
		if (Definition == nullptr)
		{
			return false;
		}
		const int32 CopiedPP = GetCopiedPP(Definition->BasePP);
		CopiedMoves.Add({Move.SlotIndex, Move.MoveId, CopiedPP, CopiedPP});
	}

	FBattleOwnFormState OwnForm;
	OwnForm.SpeciesFormId = User.SpeciesFormId;
	OwnForm.PermanentStats = User.PermanentStats;
	OwnForm.Moves = MoveTemp(User.Moves);
	User.OwnForm = MoveTemp(OwnForm);

	const int32 MaxHP = User.PermanentStats.MaxHP;
	User.SpeciesFormId = Target.SpeciesFormId;
	User.PermanentStats = Target.PermanentStats;
	User.PermanentStats.MaxHP = MaxHP;
	User.Moves = MoveTemp(CopiedMoves);
	User.Stages = Target.Stages;
	// The lock named one of the battler's own moves.
	User.HeldItem.ChoiceLockedMoveId = FMoveId();
	if (User.AbilityId != Target.AbilityId)
	{
		User.ReplaceAbility(Target.AbilityId);
		User.FlashFireCharge.bCharged = false;
		User.bLostHeldItemSinceEntry = false;
	}
	BattleTransformPrivate::CopyFocusEnergy(Target, NextConditionCreationOrdinal, User);
	User.OverriddenTypes = Target.OverriddenTypes;
	BattleTypeLoss::CopyMarker(Target, NextConditionCreationOrdinal, User);
	return true;
}

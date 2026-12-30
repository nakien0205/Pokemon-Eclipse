#include "BattleHitControl.h"

#include "Battle/BattleSnapshot.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"

namespace BattleHitControlPrivate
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

	bool IsForesightMoveType(const EPokemonType MoveType)
	{
		return MoveType == EPokemonType::Normal || MoveType == EPokemonType::Fighting;
	}

	bool IsMiracleEyeMoveType(const EPokemonType MoveType)
	{
		return MoveType == EPokemonType::Psychic;
	}
}

FConditionId BattleHitControl::GetForesightId()
{
	return BattleHitControlPrivate::MakeId<FConditionId>(TEXT("Condition.Foresight"));
}

FConditionId BattleHitControl::GetMiracleEyeId()
{
	return BattleHitControlPrivate::MakeId<FConditionId>(TEXT("Condition.MiracleEye"));
}

bool BattleHitControl::IsIdentificationCondition(const FConditionId& ConditionId)
{
	return ConditionId == GetForesightId() || ConditionId == GetMiracleEyeId();
}

bool BattleHitControl::HasForesight(const FBattleBattlerState& Battler)
{
	return BattleHitControlPrivate::HasCondition(Battler, GetForesightId());
}

bool BattleHitControl::HasMiracleEye(const FBattleBattlerState& Battler)
{
	return BattleHitControlPrivate::HasCondition(Battler, GetMiracleEyeId());
}

bool BattleHitControl::IsIdentificationBlocked(
	const FBattleBattlerState& Battler,
	const FConditionId& RequestedConditionId)
{
	return IsIdentificationCondition(RequestedConditionId)
		&& (HasForesight(Battler) || HasMiracleEye(Battler));
}

bool BattleHitControl::IgnoresGhostImmunity(
	const FBattleBattlerState& Target,
	const EPokemonType MoveType)
{
	return HasForesight(Target) && BattleHitControlPrivate::IsForesightMoveType(MoveType);
}

bool BattleHitControl::IgnoresGhostImmunity(
	const FBattleObservedBattler& Target,
	const EPokemonType MoveType)
{
	return Target.bHasForesight && BattleHitControlPrivate::IsForesightMoveType(MoveType);
}

bool BattleHitControl::IgnoresDarkImmunity(
	const FBattleBattlerState& Target,
	const EPokemonType MoveType)
{
	return HasMiracleEye(Target) && BattleHitControlPrivate::IsMiracleEyeMoveType(MoveType);
}

bool BattleHitControl::IgnoresDarkImmunity(
	const FBattleObservedBattler& Target,
	const EPokemonType MoveType)
{
	return Target.bHasMiracleEye && BattleHitControlPrivate::IsMiracleEyeMoveType(MoveType);
}

bool BattleHitControl::IgnoresPositiveEvasion(const FBattleBattlerState& Target)
{
	return HasForesight(Target) || HasMiracleEye(Target);
}

bool BattleHitControl::IsLockedOnto(
	const FBattleBattlerState& User,
	const FBattlerId TargetBattlerId)
{
	if (!TargetBattlerId.IsValid())
	{
		return false;
	}
	const FConditionId LockOnId = FBattleVolatileRules::GetLockOnId();
	return User.Volatiles.ContainsByPredicate(
		[&LockOnId, TargetBattlerId](const FBattleConditionState& Condition)
		{
			return Condition.ConditionId == LockOnId
				&& Condition.SourceBattlerId == TargetBattlerId;
		});
}

bool BattleHitControl::HasAirborneVolatile(const FBattleBattlerState& Battler)
{
	return BattleHitControlPrivate::HasCondition(Battler, FBattleVolatileRules::GetMagnetRiseId())
		|| BattleHitControlPrivate::HasCondition(Battler, FBattleVolatileRules::GetTelekinesisId());
}

bool BattleHitControl::IsTelekinesisActive(const FBattleBattlerState& Battler)
{
	return BattleHitControlPrivate::HasCondition(Battler, FBattleVolatileRules::GetTelekinesisId());
}

bool BattleHitControl::IsTelekinesisImmuneSpecies(const FSpeciesFormId& SpeciesFormId)
{
	static const FSpeciesFormId DiglettId =
		BattleHitControlPrivate::MakeId<FSpeciesFormId>(TEXT("Species.Diglett"));
	static const FSpeciesFormId DugtrioId =
		BattleHitControlPrivate::MakeId<FSpeciesFormId>(TEXT("Species.Dugtrio"));
	return SpeciesFormId == DiglettId || SpeciesFormId == DugtrioId;
}

bool BattleHitControl::IsGravityBannedMove(const FBattleMoveDefinition& Move)
{
	return EnumHasAnyFlags(Move.Traits, EBattleMoveTraits::GravityBanned);
}

bool BattleHitControl::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	const bool bHasLockOn = Move.Effects.ContainsByPredicate(
		[](const FBattleMoveEffectDescriptor& Effect)
		{
			return Effect.Kind == EBattleMoveEffectKind::LockOnTarget;
		});
	if (!bHasLockOn)
	{
		return true;
	}
	if (Move.Category != EBattleMoveCategory::Status
		|| Move.TargetClass != EBattleTargetClass::SelectedOpponent
		|| Move.Effects.Num() != 1)
	{
		return false;
	}
	const FBattleMoveEffectDescriptor& Effect = Move.Effects[0];
	return Effect.Target == EBattleEffectTarget::ResolvedTarget
		&& !Effect.ConditionId.IsValid()
		&& Effect.ChanceNumerator == 1
		&& Effect.ChanceDenominator == 1
		&& Effect.Flags == EBattleMoveEffectFlags::None
		&& Effect.DurationTurns == 0
		&& Effect.LayerCount == 0;
}

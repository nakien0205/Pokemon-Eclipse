#include "BattleSleepAndCountdowns.h"

#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "BattleEffectiveTypes.h"

namespace BattleSleepAndCountdownsPrivate
{
	bool HasPrimaryCleanEffect(const FBattleMoveEffectDescriptor& Effect)
	{
		return !Effect.ConditionId.IsValid()
			&& static_cast<uint8>(Effect.Stat) > static_cast<uint8>(EBattleStat::Evasion)
			&& Effect.Flags == EBattleMoveEffectFlags::None
			&& Effect.ChanceNumerator == 1
			&& Effect.ChanceDenominator == 1;
	}
}

bool BattleSleepAndCountdowns::IsCurseMove(const FBattleMoveDefinition& Move)
{
	return Move.Effects.ContainsByPredicate(
		[](const FBattleMoveEffectDescriptor& Effect)
		{
			return Effect.Kind == EBattleMoveEffectKind::Curse;
		});
}

bool BattleSleepAndCountdowns::IsPerishSongMove(const FBattleMoveDefinition& Move)
{
	return Move.Effects.ContainsByPredicate(
		[](const FBattleMoveEffectDescriptor& Effect)
		{
			return Effect.Kind == EBattleMoveEffectKind::PerishSong;
		});
}

bool BattleSleepAndCountdowns::IsUsableWhileAsleep(const FBattleMoveDefinition& Move)
{
	return EnumHasAllFlags(Move.Traits, EBattleMoveTraits::UsableWhileAsleep);
}

bool BattleSleepAndCountdowns::IsUproarMove(const FBattleMoveDefinition& Move)
{
	return EnumHasAllFlags(Move.Traits, EBattleMoveTraits::UproarLock);
}

bool BattleSleepAndCountdowns::HasGhostType(const FBattleEffectiveTypes& Types)
{
	return Types.PrimaryType == EPokemonType::Ghost
		|| Types.SecondaryType == EPokemonType::Ghost;
}

EBattleTargetClass BattleSleepAndCountdowns::ResolveMoveTargetClass(
	const FBattleMoveDefinition& Move,
	const FBattleEffectiveTypes& UserTypes)
{
	if (IsCurseMove(Move) && !HasGhostType(UserTypes))
	{
		return EBattleTargetClass::Self;
	}
	return Move.TargetClass;
}

int32 BattleSleepAndCountdowns::GetGhostCurseHPCost(const int32 UserMaxHP)
{
	return UserMaxHP > 0 ? FMath::Max(1, UserMaxHP / 2) : 0;
}

bool BattleSleepAndCountdowns::IsUproarActive(
	const TConstArrayView<FBattleActivePositionState> ActivePositions,
	const TConstArrayView<FBattleBattlerState> Battlers)
{
	const FConditionId UproarId = FBattleVolatileRules::GetUproarId();
	for (const FBattleActivePositionState& Position : ActivePositions)
	{
		if (!Position.bAvailable || !Position.BattlerId.IsValid())
		{
			continue;
		}
		const FBattleBattlerState* Battler = Battlers.FindByPredicate(
			[&Position](const FBattleBattlerState& Candidate)
			{
				return Candidate.BattlerId == Position.BattlerId;
			});
		if (Battler == nullptr
			|| Battler->CurrentHP <= 0
			|| Battler->bFainted
			|| Battler->bCaptured
			|| Battler->bRemoved)
		{
			continue;
		}
		if (Battler->Volatiles.ContainsByPredicate(
				[&UproarId](const FBattleConditionState& Condition)
				{
					return Condition.ConditionId == UproarId;
				}))
		{
			return true;
		}
	}
	return false;
}

bool BattleSleepAndCountdowns::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	using namespace BattleSleepAndCountdownsPrivate;
	const bool bDamaging = Move.Category == EBattleMoveCategory::Physical
		|| Move.Category == EBattleMoveCategory::Special;

	if (IsUproarMove(Move)
		&& (!bDamaging
			|| Move.TargetClass != EBattleTargetClass::RandomLegalOpponent
			|| EnumHasAllFlags(Move.Flags, EBattleMoveFlags::RampageLock)))
	{
		return false;
	}

	const bool bHasCurse = IsCurseMove(Move);
	if (bHasCurse)
	{
		if (Move.Category != EBattleMoveCategory::Status
			|| Move.TargetClass != EBattleTargetClass::SelectedOtherBattler
			|| Move.Effects.Num() != 1
			|| Move.Effects[0].Target != EBattleEffectTarget::ResolvedTarget
			|| !HasPrimaryCleanEffect(Move.Effects[0]))
		{
			return false;
		}
	}

	const bool bHasPerishSong = IsPerishSongMove(Move);
	if (bHasPerishSong)
	{
		if (Move.Category != EBattleMoveCategory::Status
			|| Move.TargetClass != EBattleTargetClass::Field
			|| Move.Effects.Num() != 1
			|| Move.Effects[0].Target != EBattleEffectTarget::Field
			|| !EnumHasAllFlags(Move.Flags, EBattleMoveFlags::Sound | EBattleMoveFlags::BypassesSubstitute)
			|| !HasPrimaryCleanEffect(Move.Effects[0]))
		{
			return false;
		}
	}

	return true;
}

bool BattleSleepAndCountdowns::RequiresCurseCondition(const FBattleMoveDefinition& Move)
{
	return IsCurseMove(Move);
}

bool BattleSleepAndCountdowns::RequiresPerishSongCondition(const FBattleMoveDefinition& Move)
{
	return IsPerishSongMove(Move);
}

bool BattleSleepAndCountdowns::RequiresUproarCondition(const FBattleMoveDefinition& Move)
{
	return IsUproarMove(Move);
}

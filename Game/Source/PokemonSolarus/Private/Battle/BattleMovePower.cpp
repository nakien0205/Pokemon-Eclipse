#include "Battle/BattleMovePower.h"

#include "Battle/BattleDirectDamage.h"
#include "Battle/BattleMajorStatus.h"
#include "BattleMagnitude.h"
#include "BattleRollout.h"
#include "BattleStockpile.h"

namespace BattleMovePowerPrivate
{
	bool IsKnownRule(const EBattleMovePowerRule Rule)
	{
		return static_cast<uint8>(Rule) <= static_cast<uint8>(EBattleMovePowerRule::StockpileLayers);
	}

	bool IsDamaging(const FBattleMoveDefinition& Move)
	{
		return Move.Category == EBattleMoveCategory::Physical
			|| Move.Category == EBattleMoveCategory::Special;
	}

	bool IsHPValid(const int32 CurrentHP, const int32 MaximumHP)
	{
		return MaximumHP >= 1 && CurrentHP >= 0 && CurrentHP <= MaximumHP;
	}

	/** Gyro Ball: 25 x target Speed / user Speed + 1, at most 150; 1 when the user has no Speed. */
	int32 GetSlowerUserPower(const int32 UserSpeed, const int32 TargetSpeed)
	{
		return UserSpeed == 0
			? 1
			: static_cast<int32>(FMath::Min<int64>(150, 25 * static_cast<int64>(TargetSpeed) / UserSpeed + 1));
	}

	/** Electro Ball: stepped by how many whole times the user's Speed contains the target's. */
	int32 GetFasterUserPower(const int32 UserSpeed, const int32 TargetSpeed)
	{
		constexpr int32 PowerByRatio[] = {40, 60, 80, 120, 150};
		const int32 Ratio = TargetSpeed == 0 ? 0 : UserSpeed / TargetSpeed;
		return PowerByRatio[FMath::Min(Ratio, static_cast<int32>(UE_ARRAY_COUNT(PowerByRatio)) - 1)];
	}

	/** Wring Out: 120 x remaining HP fraction, with the games' 4096-step rounding. */
	int32 GetTargetRemainingHPPower(const int32 CurrentHP, const int32 MaximumHP)
	{
		const int64 FractionQ12 = static_cast<int64>(CurrentHP) * 4096 / MaximumHP;
		const int64 Power = (120 * (100 * FractionQ12) + 2048 - 1) / 4096 / 100;
		return static_cast<int32>(FMath::Max<int64>(1, Power));
	}

	/** Flail and Reversal: stepped by the user's remaining 48ths of its HP. */
	int32 GetUserMissingHPPower(const int32 CurrentHP, const int32 MaximumHP)
	{
		const int64 Remaining48ths = static_cast<int64>(CurrentHP) * 48 / MaximumHP;
		return Remaining48ths < 2 ? 200
			: Remaining48ths < 5 ? 150
			: Remaining48ths < 10 ? 100
			: Remaining48ths < 17 ? 80
			: Remaining48ths < 33 ? 40
			: 20;
	}
}

bool FBattleMovePowerRules::ComputesWholePower(const EBattleMovePowerRule Rule)
{
	return Rule == EBattleMovePowerRule::SlowerUser
		|| Rule == EBattleMovePowerRule::FasterUser
		|| Rule == EBattleMovePowerRule::TargetRemainingHP
		|| Rule == EBattleMovePowerRule::UserMissingHP
		|| Rule == EBattleMovePowerRule::TargetRaisedStages
		|| Rule == EBattleMovePowerRule::RandomMagnitude
		|| Rule == EBattleMovePowerRule::StockpileLayers;
}

bool FBattleMovePowerRules::ReadsSpeed(const EBattleMovePowerRule Rule)
{
	return Rule == EBattleMovePowerRule::SlowerUser
		|| Rule == EBattleMovePowerRule::FasterUser;
}

bool FBattleMovePowerRules::IsAuthoredPowerValid(const FBattleMoveDefinition& Move)
{
	if (!BattleMovePowerPrivate::IsDamaging(Move)
		|| FBattleDirectDamageRules::GetMoveKind(Move) != EBattleDirectDamageKind::None
		|| ComputesWholePower(Move.PowerRule))
	{
		return Move.Power == 0;
	}
	return Move.Power >= 1 && Move.Power <= MaximumAuthoredPower;
}

bool FBattleMovePowerRules::IsRuleShapeValid(const FBattleMoveDefinition& Move)
{
	return Move.PowerRule == EBattleMovePowerRule::None
		|| (BattleMovePowerPrivate::IsKnownRule(Move.PowerRule)
			&& BattleMovePowerPrivate::IsDamaging(Move)
			&& FBattleDirectDamageRules::GetMoveKind(Move) == EBattleDirectDamageKind::None
			// These rules act on one chosen opponent: a locked row keeps it, a pursuer replaces it.
			&& ((Move.PowerRule != EBattleMovePowerRule::RolloutHits
					&& Move.PowerRule != EBattleMovePowerRule::DoubleIfTargetSwitchingOut
					&& Move.PowerRule != EBattleMovePowerRule::StockpileLayers)
				|| Move.TargetClass == EBattleTargetClass::SelectedOpponent));
}

int32 FBattleMovePowerRules::SumRaisedStages(const FBattleStatStages& Stages)
{
	int32 Sum = 0;
	for (uint8 Index = 0; Index <= static_cast<uint8>(EBattleStat::Evasion); ++Index)
	{
		int32 Stage = 0;
		if (Stages.TryGetStage(static_cast<EBattleStat>(Index), Stage))
		{
			Sum += FMath::Max(0, Stage);
		}
	}
	return Sum;
}

bool FBattleMovePowerRules::TryResolvePower(
	const FBattleMoveDefinition& Move,
	const FBattleMovePowerFacts& Facts,
	int32& OutPower)
{
	using namespace BattleMovePowerPrivate;
	OutPower = 0;
	if (!IsDamaging(Move)
		|| !IsRuleShapeValid(Move)
		|| !IsAuthoredPowerValid(Move)
		|| FBattleDirectDamageRules::GetMoveKind(Move) != EBattleDirectDamageKind::None)
	{
		return false;
	}
	if (Move.PowerRule != EBattleMovePowerRule::None
		&& (!IsHPValid(Facts.UserCurrentHP, Facts.UserMaximumHP)
			|| !IsHPValid(Facts.TargetCurrentHP, Facts.TargetMaximumHP)
			|| Facts.UserSpeed < 0 || Facts.TargetSpeed < 0
			|| Facts.UserRaisedStages < 0 || Facts.TargetRaisedStages < 0))
	{
		return false;
	}

	const auto DoubleIf = [&Move](const bool bDoubles)
	{
		return bDoubles ? Move.Power * 2 : Move.Power;
	};
	switch (Move.PowerRule)
	{
	case EBattleMovePowerRule::None:
		OutPower = Move.Power;
		return true;
	case EBattleMovePowerRule::DoubleIfTargetAtHalfHPOrLess:
		OutPower = DoubleIf(static_cast<int64>(Facts.TargetCurrentHP) * 2 <= Facts.TargetMaximumHP);
		return true;
	case EBattleMovePowerRule::DoubleIfTargetAsleep:
		OutPower = DoubleIf(Facts.TargetMajorStatusId == FBattleMajorStatusRules::GetSleepId());
		return true;
	case EBattleMovePowerRule::DoubleIfTargetHasMajorStatus:
		OutPower = DoubleIf(Facts.TargetMajorStatusId.IsValid());
		return true;
	case EBattleMovePowerRule::DoubleIfTargetPoisoned:
		OutPower = DoubleIf(
			Facts.TargetMajorStatusId == FBattleMajorStatusRules::GetPoisonId()
			|| Facts.TargetMajorStatusId == FBattleMajorStatusRules::GetToxicId());
		return true;
	case EBattleMovePowerRule::DoubleIfUserHasNoItem:
		OutPower = DoubleIf(!Facts.bUserHoldsItem);
		return true;
	case EBattleMovePowerRule::SlowerUser:
		OutPower = GetSlowerUserPower(Facts.UserSpeed, Facts.TargetSpeed);
		return true;
	case EBattleMovePowerRule::FasterUser:
		OutPower = GetFasterUserPower(Facts.UserSpeed, Facts.TargetSpeed);
		return true;
	case EBattleMovePowerRule::TargetRemainingHP:
		OutPower = GetTargetRemainingHPPower(Facts.TargetCurrentHP, Facts.TargetMaximumHP);
		return true;
	case EBattleMovePowerRule::UserMissingHP:
		OutPower = GetUserMissingHPPower(Facts.UserCurrentHP, Facts.UserMaximumHP);
		return true;
	case EBattleMovePowerRule::TargetRaisedStages:
		OutPower = FMath::Min(200, 60 + 20 * Facts.TargetRaisedStages);
		return true;
	case EBattleMovePowerRule::UserRaisedStages:
		OutPower = Move.Power * (1 + Facts.UserRaisedStages);
		return true;
	case EBattleMovePowerRule::DoubleIfTargetAlreadyActed:
		OutPower = DoubleIf(Facts.bTargetAlreadyActed);
		return true;
	case EBattleMovePowerRule::DoubleIfTargetDamagedThisTurn:
		OutPower = DoubleIf(Facts.bTargetDamagedThisTurn);
		return true;
	case EBattleMovePowerRule::DoubleIfDamagedByTargetThisTurn:
		OutPower = DoubleIf(Facts.bDamagedByTargetThisTurn);
		return true;
	case EBattleMovePowerRule::DoubleIfLastMoveFailed:
		OutPower = DoubleIf(Facts.bLastMoveFailed);
		return true;
	case EBattleMovePowerRule::DoubleIfPartyMemberFaintedLastTurn:
		OutPower = DoubleIf(Facts.bPartyMemberFaintedLastTurn);
		return true;
	case EBattleMovePowerRule::RandomMagnitude:
		OutPower = FMath::Max(0, Facts.RolledPower);
		return OutPower > 0;
	case EBattleMovePowerRule::ConsecutiveHits:
		OutPower = Move.Power << FMath::Clamp(Facts.ConsecutiveHitTurns, 0, MaximumConsecutiveHitTurns);
		return true;
	case EBattleMovePowerRule::RolloutHits:
		OutPower = DoubleIf(Facts.bUserDefenseCurled)
			<< FMath::Clamp(Facts.RolloutTurnsHit, 0, FBattleRolloutRules::TotalTurns - 1);
		return true;
	case EBattleMovePowerRule::DoubleIfTargetSwitchingOut:
		OutPower = DoubleIf(Facts.bTargetSwitchingOut);
		return true;
	case EBattleMovePowerRule::StockpileLayers:
		OutPower = FBattleStockpileRules::GetSpitUpPower(Facts.StockpileLayers);
		return OutPower > 0;
	default:
		return false;
	}
}

int32 FBattleMovePowerRules::GetNeutralPower(const FBattleMoveDefinition& Move)
{
	FBattleMovePowerFacts Facts;
	Facts.UserSpeed = Facts.TargetSpeed = 100;
	Facts.UserCurrentHP = Facts.UserMaximumHP = 100;
	Facts.TargetCurrentHP = Facts.TargetMaximumHP = 100;
	Facts.bUserHoldsItem = true;
	Facts.RolledPower = BattleMagnitude::AveragePower;
	int32 Power = 0;
	return TryResolvePower(Move, Facts, Power) ? Power : Move.Power;
}

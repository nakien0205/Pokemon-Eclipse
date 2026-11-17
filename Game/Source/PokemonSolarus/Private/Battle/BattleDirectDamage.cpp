#include "Battle/BattleDirectDamage.h"

namespace BattleDirectDamagePrivate
{
	constexpr EBattleMoveEffectFlags DirectDamageFlags =
		EBattleMoveEffectFlags::FixedDamageAmount
		| EBattleMoveEffectFlags::UserLevelDamage
		| EBattleMoveEffectFlags::TargetCurrentHPFractionDamage
		| EBattleMoveEffectFlags::OneHitKnockOut;

	bool AreFactsValid(const FBattleDirectDamageFacts& Facts)
	{
		return Facts.UserLevel >= 1 && Facts.UserLevel <= 100
			&& Facts.TargetLevel >= 1 && Facts.TargetLevel <= 100
			&& Facts.TargetMaximumHP >= 1
			&& Facts.TargetCurrentHP >= 1
			&& Facts.TargetCurrentHP <= Facts.TargetMaximumHP;
	}

	bool IsMagnitudeValid(
		const EBattleDirectDamageKind Kind,
		const FBattleMoveEffectDescriptor& Effect)
	{
		switch (Kind)
		{
		case EBattleDirectDamageKind::FixedAmount:
			return Effect.MagnitudeNumerator >= 1 && Effect.MagnitudeDenominator == 1;
		case EBattleDirectDamageKind::TargetCurrentHPFraction:
			return Effect.MagnitudeNumerator >= 1
				&& Effect.MagnitudeDenominator > Effect.MagnitudeNumerator;
		case EBattleDirectDamageKind::UserLevel:
		case EBattleDirectDamageKind::OneHitKnockOut:
			return Effect.MagnitudeNumerator == 0 && Effect.MagnitudeDenominator == 1;
		default:
			return false;
		}
	}
}

EBattleDirectDamageKind FBattleDirectDamageRules::GetKind(
	const FBattleMoveEffectDescriptor& Effect)
{
	using namespace BattleDirectDamagePrivate;
	const EBattleMoveEffectFlags Authored = Effect.Flags & DirectDamageFlags;
	if (Authored == EBattleMoveEffectFlags::None)
	{
		return EBattleDirectDamageKind::None;
	}
	if (Authored == EBattleMoveEffectFlags::FixedDamageAmount)
	{
		return EBattleDirectDamageKind::FixedAmount;
	}
	if (Authored == EBattleMoveEffectFlags::UserLevelDamage)
	{
		return EBattleDirectDamageKind::UserLevel;
	}
	if (Authored == EBattleMoveEffectFlags::TargetCurrentHPFractionDamage)
	{
		return EBattleDirectDamageKind::TargetCurrentHPFraction;
	}
	if (Authored == EBattleMoveEffectFlags::OneHitKnockOut)
	{
		return EBattleDirectDamageKind::OneHitKnockOut;
	}
	return EBattleDirectDamageKind::Invalid;
}

const FBattleMoveEffectDescriptor* FBattleDirectDamageRules::FindEffect(
	const FBattleMoveDefinition& Move)
{
	return Move.Effects.FindByPredicate([](const FBattleMoveEffectDescriptor& Effect)
	{
		return Effect.Kind == EBattleMoveEffectKind::Damage
			&& GetKind(Effect) != EBattleDirectDamageKind::None;
	});
}

EBattleDirectDamageKind FBattleDirectDamageRules::GetMoveKind(
	const FBattleMoveDefinition& Move)
{
	const FBattleMoveEffectDescriptor* Effect = FindEffect(Move);
	return Effect != nullptr ? GetKind(*Effect) : EBattleDirectDamageKind::None;
}

bool FBattleDirectDamageRules::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	using namespace BattleDirectDamagePrivate;
	bool bHasDirectDamage = false;
	bool bHasMultiHit = false;
	for (const FBattleMoveEffectDescriptor& Effect : Move.Effects)
	{
		bHasMultiHit |= Effect.Kind == EBattleMoveEffectKind::MultiHit;
		const EBattleDirectDamageKind Kind = GetKind(Effect);
		if (Kind == EBattleDirectDamageKind::None)
		{
			continue;
		}
		if (Effect.Kind != EBattleMoveEffectKind::Damage
			|| Kind == EBattleDirectDamageKind::Invalid
			|| !IsMagnitudeValid(Kind, Effect))
		{
			return false;
		}
		bHasDirectDamage = true;
	}
	if (!bHasDirectDamage)
	{
		return true;
	}
	return Move.Power == 0
		&& !bHasMultiHit
		&& !EnumHasAnyFlags(
			Move.Flags,
			EBattleMoveFlags::AlwaysCritical | EBattleMoveFlags::NeverCritical
				| EBattleMoveFlags::HighCriticalRatio);
}

bool FBattleDirectDamageRules::IsOneHitKnockOutBlockedByLevel(
	const FBattleDirectDamageFacts& Facts)
{
	return Facts.TargetLevel > Facts.UserLevel;
}

bool FBattleDirectDamageRules::TryResolveOneHitKnockOutAccuracy(
	const int32 AuthoredAccuracy,
	const FBattleDirectDamageFacts& Facts,
	int32& OutAccuracy)
{
	OutAccuracy = 0;
	if (AuthoredAccuracy < 1
		|| AuthoredAccuracy > MaximumAccuracy
		|| !BattleDirectDamagePrivate::AreFactsValid(Facts)
		|| IsOneHitKnockOutBlockedByLevel(Facts))
	{
		return false;
	}
	OutAccuracy = FMath::Min(
		MaximumAccuracy,
		AuthoredAccuracy + Facts.UserLevel - Facts.TargetLevel);
	return true;
}

bool FBattleDirectDamageRules::TryResolveDamage(
	const FBattleMoveEffectDescriptor& Effect,
	const FBattleDirectDamageFacts& Facts,
	int32& OutDamage)
{
	using namespace BattleDirectDamagePrivate;
	OutDamage = 0;
	const EBattleDirectDamageKind Kind = GetKind(Effect);
	if (Effect.Kind != EBattleMoveEffectKind::Damage
		|| !IsMagnitudeValid(Kind, Effect)
		|| !AreFactsValid(Facts))
	{
		return false;
	}
	switch (Kind)
	{
	case EBattleDirectDamageKind::FixedAmount:
		OutDamage = Effect.MagnitudeNumerator;
		return true;
	case EBattleDirectDamageKind::UserLevel:
		OutDamage = Facts.UserLevel;
		return true;
	case EBattleDirectDamageKind::TargetCurrentHPFraction:
	{
		const int64 Scaled = static_cast<int64>(Facts.TargetCurrentHP)
			* Effect.MagnitudeNumerator / Effect.MagnitudeDenominator;
		OutDamage = FMath::Max<int32>(1, static_cast<int32>(Scaled));
		return true;
	}
	case EBattleDirectDamageKind::OneHitKnockOut:
		if (IsOneHitKnockOutBlockedByLevel(Facts))
		{
			return false;
		}
		// Maximum HP guarantees the knockout also breaks a Substitute.
		OutDamage = Facts.TargetMaximumHP;
		return true;
	default:
		return false;
	}
}

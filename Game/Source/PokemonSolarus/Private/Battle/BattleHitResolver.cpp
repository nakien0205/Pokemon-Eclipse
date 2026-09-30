#include "Battle/BattleHitResolver.h"

#include "Battle/BattleStatCalculator.h"

namespace BattleHitResolverPrivate
{
	bool IsActionRandomContextValid(const FBattleRandomContext& Context)
	{
		return Context.IsValid() && Context.ActionId.IsValid();
	}

	void SetCriticalBehavior(FBattleCriticalCheckResult& Result)
	{
		const bool bCritical = Result.Outcome == EBattleCriticalCheckOutcome::Critical;
		Result.bIgnoreNegativeOffensiveStage = bCritical;
		Result.bIgnorePositiveDefensiveStage = bCritical;
		Result.bIgnoreScreens = bCritical;
	}
}

bool FBattleHitResolver::TryResolveAccuracy(
	const FBattleAccuracyCheckInput& Input,
	IBattleRandom& Random,
	FBattleAccuracyCheckResult& OutResult,
	EBattleHitResolverError& OutError)
{
	OutResult = FBattleAccuracyCheckResult();
	OutError = EBattleHitResolverError::None;

	if (Input.bAlwaysHits)
	{
		if (Input.BaseAccuracy != 0)
		{
			OutError = EBattleHitResolverError::InvalidAccuracy;
			return false;
		}
		OutResult.Outcome = EBattleAccuracyCheckOutcome::Hit;
		return true;
	}

	FBattleStatStages DefenderStages = Input.DefenderStages;
	if (Input.bIgnoreDefenderEvasion)
	{
		int32 EvasionStage = 0;
		if (!DefenderStages.TryGetStage(EBattleStat::Evasion, EvasionStage))
		{
			OutError = EBattleHitResolverError::InvalidAccuracy;
			return false;
		}
		if (EvasionStage != 0
			&& DefenderStages.ApplyChange(EBattleStat::Evasion, -EvasionStage).Outcome
				== EBattleStatStageChangeOutcome::Invalid)
		{
			OutError = EBattleHitResolverError::InvalidAccuracy;
			return false;
		}
	}
	if (Input.BaseAccuracy <= 0
		|| Input.BaseAccuracy > 100
		|| !FBattleStatCalculator::TryCalculateEffectiveAccuracy(
			Input.BaseAccuracy,
			Input.AttackerStages,
			DefenderStages,
			OutResult.EffectiveAccuracy))
	{
		OutResult = FBattleAccuracyCheckResult();
		OutError = EBattleHitResolverError::InvalidAccuracy;
		return false;
	}
	int64 AccuracyModifierChainQ12 = 4096;
	for (const int32 ModifierQ12 : Input.AccuracyModifiersQ12)
	{
		if (ModifierQ12 <= 0 || ModifierQ12 > 8192)
		{
			OutError = EBattleHitResolverError::InvalidAccuracy;
			return false;
		}
		AccuracyModifierChainQ12 = (AccuracyModifierChainQ12 * ModifierQ12 + 2048) / 4096;
		if (AccuracyModifierChainQ12 <= 0
			|| AccuracyModifierChainQ12 > TNumericLimits<int32>::Max())
		{
			OutError = EBattleHitResolverError::InvalidAccuracy;
			return false;
		}
	}
	if (!Input.AccuracyModifiersQ12.IsEmpty())
	{
		const int64 Modified = (static_cast<int64>(OutResult.EffectiveAccuracy)
			* AccuracyModifierChainQ12 + 2047) / 4096;
		if (Modified < 0 || Modified > TNumericLimits<int32>::Max())
		{
			OutError = EBattleHitResolverError::InvalidAccuracy;
			return false;
		}
		OutResult.EffectiveAccuracy = static_cast<int32>(Modified);
	}

	if (!BattleHitResolverPrivate::IsActionRandomContextValid(Input.RandomContext))
	{
		OutResult = FBattleAccuracyCheckResult();
		OutError = EBattleHitResolverError::InvalidRandomContext;
		return false;
	}

	if (!Random.TryDrawUniform(0, 99, Input.RandomContext, OutResult.Draw))
	{
		OutResult = FBattleAccuracyCheckResult();
		OutError = EBattleHitResolverError::RandomFailure;
		return false;
	}

	OutResult.bDrawConsumed = true;
	OutResult.Outcome = OutResult.Draw.Result < static_cast<uint32>(OutResult.EffectiveAccuracy)
		? EBattleAccuracyCheckOutcome::Hit
		: EBattleAccuracyCheckOutcome::Miss;
	return true;
}

bool FBattleHitResolver::TryResolveCritical(
	const FBattleCriticalCheckInput& Input,
	IBattleRandom& Random,
	FBattleCriticalCheckResult& OutResult,
	EBattleHitResolverError& OutError)
{
	OutResult = FBattleCriticalCheckResult();
	OutError = EBattleHitResolverError::None;

	if (Input.Mode == EBattleCriticalCheckMode::Always)
	{
		OutResult.bCriticalCandidate = true;
		OutResult.Outcome = Input.bDefenderBlocksCritical
			? EBattleCriticalCheckOutcome::Blocked
			: EBattleCriticalCheckOutcome::Critical;
		BattleHitResolverPrivate::SetCriticalBehavior(OutResult);
		return true;
	}
	if (Input.Mode == EBattleCriticalCheckMode::Never)
	{
		OutResult.Outcome = EBattleCriticalCheckOutcome::NotCritical;
		return true;
	}
	if (Input.Mode != EBattleCriticalCheckMode::Standard)
	{
		OutError = EBattleHitResolverError::InvalidCriticalMode;
		return false;
	}

	const int64 ModifiedStage = static_cast<int64>(Input.BaseStage)
		+ static_cast<int64>(Input.StageModifier);
	OutResult.ResolvedStage = static_cast<int32>(FMath::Clamp<int64>(ModifiedStage, 0, 4));
	if (OutResult.ResolvedStage == 0)
	{
		OutResult.Outcome = EBattleCriticalCheckOutcome::NotCritical;
		return true;
	}

	if (!BattleHitResolverPrivate::IsActionRandomContextValid(Input.RandomContext))
	{
		OutResult = FBattleCriticalCheckResult();
		OutError = EBattleHitResolverError::InvalidRandomContext;
		return false;
	}

	static constexpr uint32 InclusiveMaximumByStage[] = {0, 23, 7, 1, 0};
	const uint32 InclusiveMaximum = InclusiveMaximumByStage[OutResult.ResolvedStage];
	if (!Random.TryDrawUniform(0, InclusiveMaximum, Input.RandomContext, OutResult.Draw))
	{
		OutResult = FBattleCriticalCheckResult();
		OutError = EBattleHitResolverError::RandomFailure;
		return false;
	}

	OutResult.bDrawConsumed = true;
	OutResult.bCriticalCandidate = OutResult.Draw.Result == 0;
	if (!OutResult.bCriticalCandidate)
	{
		OutResult.Outcome = EBattleCriticalCheckOutcome::NotCritical;
	}
	else
	{
		OutResult.Outcome = Input.bDefenderBlocksCritical
			? EBattleCriticalCheckOutcome::Blocked
			: EBattleCriticalCheckOutcome::Critical;
	}
	BattleHitResolverPrivate::SetCriticalBehavior(OutResult);
	return true;
}

#include "BattleEngineAbilityPressure.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleFieldSideConditions.h"

namespace BattleEngineAbilityPressurePrivate
{
	/** Moves that reach every opposing holder without naming a battler. */
	bool ReachesEveryOpposingHolder(const FBattleMoveDefinition& Move)
	{
		return Move.TargetClass == EBattleTargetClass::Field
			|| Move.TargetClass == EBattleTargetClass::BothSides
			|| Move.Effects.ContainsByPredicate(
				[](const FBattleMoveEffectDescriptor& Effect)
				{
					return Effect.ConditionId == FBattleFieldSideConditionRules::GetSpikesId()
						|| Effect.ConditionId == FBattleFieldSideConditionRules::GetToxicSpikesId()
						|| Effect.ConditionId == FBattleFieldSideConditionRules::GetStealthRockId();
				});
	}
}

int32 BattleEngineAbilityPressure::CountExtraPP(
	const FBattleEngineState& State,
	const FBattleMoveDefinition& Move,
	const EBattleSide UserSide,
	const FBattleTargetResolutionResult& TargetResolution)
{
	if (TargetResolution.Outcome != EBattleTargetResolutionOutcome::Resolved)
	{
		return 0;
	}
	const bool bEveryHolder =
		BattleEngineAbilityPressurePrivate::ReachesEveryOpposingHolder(Move);
	int32 ExtraPP = 0;
	for (const FBattleActivePositionState& Active : State.ActivePositions)
	{
		const FBattleBattlerState* Holder = State.FindBattler(Active.BattlerId);
		if (!Active.bAvailable || Holder == nullptr
			|| Active.ActiveSlotId.GetSide() == UserSide
			|| (!bEveryHolder && !TargetResolution.Targets.ContainsByPredicate(
				[&Active](const FBattleResolvedTarget& Target)
				{
					return Target.GetKind() == EBattleResolvedTargetKind::Battler
						&& Target.GetBattler().BattlerId == Active.BattlerId;
				})))
		{
			continue;
		}
		ExtraPP += FBattleAbilityRules::GetPressureExtraPP(
			Holder->AbilityId, Holder->bAbilitySuppressed,
			Holder->CurrentHP > 0 && !Holder->bFainted
				&& !Holder->bCaptured && !Holder->bRemoved);
	}
	return ExtraPP;
}

#pragma once

#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleStatCalculator.h"
#include "BattleEngineAbilityStatChange.h"

/** Download's entry boost (Gen VII): Sp. Atk +1 or Attack +1 from the opponents' defenses. */
namespace BattleEngineAbilityDownload
{
	/** Totals living active opponents' Defense and Sp. Def with stat stages and Wonder Room. */
	template <typename TState>
	bool TryTotalOpponentDefenses(
		TState& State,
		const EBattleSide OwnerSide,
		int64& OutDefense,
		int64& OutSpecialDefense)
	{
		OutDefense = 0;
		OutSpecialDefense = 0;
		for (const FBattleActivePositionState& Active : State.ActivePositions)
		{
			const FBattleBattlerState* Opponent = State.FindBattler(Active.BattlerId);
			if (!Active.bAvailable || Active.ActiveSlotId.GetSide() == OwnerSide
				|| Opponent == nullptr || Opponent->CurrentHP <= 0 || Opponent->bFainted
				|| Opponent->bCaptured || Opponent->bRemoved)
			{
				continue;
			}
			bool bWonderRoom = false;
			int32 Defense = 0;
			int32 SpecialDefense = 0;
			if (!BattleEngineTriggerRuntimePrivate::TryIsFieldSideConditionActiveForPhase(
					State, FBattleFieldSideConditionRules::GetWonderRoomId(),
					TOptional<EBattleSide>(), EBattleTriggerPhase::BeforeDamage,
					Active.ActiveSlotId, bWonderRoom)
				|| !FBattleStatCalculator::TryCalculateEffectiveStat(
					Opponent->PermanentStats, Opponent->Stages,
					FBattleFieldSideConditionRules::ResolveWonderRoomDefensiveStat(
						bWonderRoom, EBattleStat::Defense), Defense)
				|| !FBattleStatCalculator::TryCalculateEffectiveStat(
					Opponent->PermanentStats, Opponent->Stages,
					FBattleFieldSideConditionRules::ResolveWonderRoomDefensiveStat(
						bWonderRoom, EBattleStat::SpecialDefense), SpecialDefense))
			{
				return false;
			}
			OutDefense += Defense;
			OutSpecialDefense += SpecialDefense;
		}
		return true;
	}

	/** Resolves one dispatched Download entry request for its active, living owner. */
	template <typename TState>
	bool TryResolveEntry(
		TState& State,
		const FBattleTriggerEffectRequest& Request,
		FBattleBattlerState& Owner,
		const FBattleActivePositionState& OwnerActive,
		const FResolutionId ResolutionId,
		const EBattleActionKind ActionKind,
		TArray<FBattleEvent>& Events)
	{
		int64 TotalDefense = 0;
		int64 TotalSpecialDefense = 0;
		if (!TryTotalOpponentDefenses(State, OwnerActive.ActiveSlotId.GetSide(),
				TotalDefense, TotalSpecialDefense))
		{
			return false;
		}
		FBattleAbilityStatChange Boost;
		FBattleStatStageChangeResult Change;
		if (FBattleAbilityRules::TryGetDownloadBoost(Owner.AbilityId, Owner.bAbilitySuppressed,
				TotalDefense, TotalSpecialDefense, Boost))
		{
			Change = Owner.Stages.ApplyChange(Boost.Stat, Boost.Delta);
		}
		const bool bApplied = Change.Outcome == EBattleStatStageChangeOutcome::Applied;
		TOptional<FBattleAbilityItemActivationFact> Fact;
		if (!BattleEngineTriggerRuntimePrivate::TryRecordAbilityActivation(State, Request,
				bApplied ? EBattleAbilityItemActivationOutcome::Applied
					: Owner.bAbilitySuppressed
						? EBattleAbilityItemActivationOutcome::Suppressed
						: EBattleAbilityItemActivationOutcome::Ineligible,
				Fact))
		{
			return false;
		}
		if (!bApplied)
		{
			return true;
		}
		if (!Fact.IsSet())
		{
			return false;
		}
		FBattleEventTarget Target;
		Target.TrainerId = Owner.TrainerId;
		Target.BattlerId = Owner.BattlerId;
		Target.ActiveSlotId = OwnerActive.ActiveSlotId;
		Events.Add(BattleEngineEventsPrivate::MakeAbilityActivationEvent(
			State, ResolutionId, FActionId(), ActionKind, Request, Fact.GetValue(), &Target));
		BattleEngineAbilityStatChange::AppendStageEvent(State, Owner, OwnerActive, Boost.Stat,
			Change, ResolutionId, FActionId(), ActionKind, Events);
		return true;
	}
}

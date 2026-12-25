#pragma once

#include "Battle/BattleAbility.h"
#include "Battle/BattleRandom.h"
#include "Battle/BattleState.h"
#include "BattleEngineCheckpointState.h"

/**
 * Random stream for a switch checkpoint whose entry may draw: a Forewarn or Trace entrant, an
 * Imposter entrant that may copy either, or a waiting Trace holder that may copy the entrant.
 * Every other switch opens no transaction and stays draw-free.
 */
class FBattleEntryRandomStage
{
public:
	~FBattleEntryRandomStage()
	{
		if (Transaction.IsValid())
		{
			Transaction->Rollback();
		}
	}

	/** Opens the stream when the entrant needs one and attaches it to the staged view. */
	template <typename TView>
	[[nodiscard]] bool TryBegin(
		FBattleEngineState& State,
		const FBattlerId EntrantId,
		const FResolutionId ResolutionId,
		const FActionId ActionId,
		TView& View)
	{
		const FBattleBattlerState* Entrant = View.FindBattler(EntrantId);
		if (Entrant == nullptr)
		{
			return false;
		}
		const bool bTraceActive = View.ActivePositions.ContainsByPredicate(
			[&View](const FBattleActivePositionState& Active)
			{
				const FBattleBattlerState* Battler = View.FindBattler(Active.BattlerId);
				return Active.bAvailable && Battler != nullptr
					&& Battler->AbilityId == FBattleAbilityRules::GetTraceId();
			});
		if (!bTraceActive && Entrant->AbilityId != FBattleAbilityRules::GetForewarnId()
			&& Entrant->AbilityId != FBattleAbilityRules::GetTraceId()
			&& Entrant->AbilityId != FBattleAbilityRules::GetImposterId())
		{
			return true;
		}
		if (!State.Random.IsValid()
			|| !State.Random->TryCreateTransaction(ResolutionId, ActionId, Transaction)
			|| !Transaction.IsValid())
		{
			return false;
		}
		View.RandomSource = {Transaction.Get(), ActionId};
		return true;
	}

	/** Publishes the staged draws; call once every other staged change has been validated. */
	[[nodiscard]] bool TryCommit(
		FBattleEngineState& State,
		const FResolutionId ResolutionId,
		const FActionId ActionId)
	{
		if (!Transaction.IsValid())
		{
			return true;
		}
		EBattleRandomTransactionCommitError Error = EBattleRandomTransactionCommitError::None;
		const bool bCommitted = Transaction->TryCommit(*State.Random, ResolutionId, ActionId, Error);
		if (bCommitted)
		{
			Transaction.Reset();
		}
		return bCommitted;
	}

private:
	TUniquePtr<IBattleRandomTransaction> Transaction;
};

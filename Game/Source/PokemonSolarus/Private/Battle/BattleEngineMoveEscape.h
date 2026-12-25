#pragma once

#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleState.h"

/** Teleport (Gen VII): a move that ends a wild battle. */
namespace BattleEngineMoveEscape
{
	/**
	 * Why the battle ends when this user leaves it with a move, or unset when the move fails.
	 * The player follows the Run rules without the Speed roll. A wild Pokemon leaves only as the
	 * last one of its side, and not while an ability traps it.
	 */
	[[nodiscard]] TOptional<EBattleOutcomeCause> FindCause(
		const FBattleEngineState& State,
		FBattlerId UserId);

	/** Ends the projected battle as an escape when the move's result asks for it. */
	template <typename TState>
	void EndBattle(TState& State, const FBattleEffectExecutionResult& Result)
	{
		if (!Result.EscapeCause.IsSet())
		{
			return;
		}
		State.Phase = EBattlePhase::Terminal;
		State.Outcome = EBattleOutcome::Escape;
		State.OutcomeCause = Result.EscapeCause.GetValue();
		State.PendingDecision.Reset();
		State.PendingDecisionRequests.Reset();
		State.PendingReplacements.Reset();
	}
}

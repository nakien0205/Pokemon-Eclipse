#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

struct FBattleActivePositionState;
struct FBattleBattlerState;
struct FBattleConditionState;
class FBattleEngineState;
class FBattleEvent;

/** End-of-turn handlers for Batch 29 volatiles (Nightmare, Curse, Yawn, Perish Song, Uproar). */
namespace BattleEngineSleepAndCountdownsEndTurn
{
	/** Handles Condition.Yawn at EndTurn order 23: ticks down or puts the target to sleep if still eligible. */
	void ResolveYawn(
		FBattleEngineState& State,
		FBattleBattlerState& Battler,
		const FBattleActivePositionState& Active,
		FBattleConditionState& Condition,
		FResolutionId ResolutionId,
		TArray<FBattleEvent>& Events);

	/**
	 * Handles Condition.PerishSong at EndTurn order 24: ticks down from 4 to 0, removes the volatile
	 * on 0, and appends BattlerId to OutFaintBattlers for simultaneous faint resolution.
	 */
	void ResolvePerishSongTick(
		FBattleEngineState& State,
		FBattleBattlerState& Battler,
		FBattleConditionState& Condition,
		TArray<FBattlerId>& OutFaintBattlers);

	/** Resolves all battlers whose Perish Song count hit 0 as one simultaneous faint batch. */
	void FlushPerishSongFaints(
		FBattleEngineState& State,
		TArray<FBattlerId>& InOutFaintBattlers,
		FResolutionId ResolutionId,
		TArray<FBattleEvent>& Events);

	/** Handles Condition.Uproar at EndTurn order 28: ends if aborted/expired, else keeps active and wakes sleepers. */
	void ResolveUproar(
		FBattleEngineState& State,
		FBattleBattlerState& Battler,
		FBattleConditionState& Condition,
		FResolutionId ResolutionId,
		TArray<FBattleEvent>& Events);
}

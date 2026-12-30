#pragma once

#include "Battle/BattleDefinitions.h"

/** Authoring validation for stat-stage transfer, setup, filtered-stage, and Stockpile moves. */
namespace BattleStatStageMoveValidation
{
	/** Validates shapes of Batch 26 effect kinds, RequiresPoisonedTarget, and StockpileLayers pairing. */
	[[nodiscard]] bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);

	/** Whether the move references Stockpile rules and therefore requires Condition.Stockpile. */
	[[nodiscard]] bool RequiresStockpileCondition(const FBattleMoveDefinition& Move);
}

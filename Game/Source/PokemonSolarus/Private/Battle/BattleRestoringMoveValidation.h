#pragma once

#include "Battle/BattleDefinitions.h"

/** Authoring rules for effects that restore HP, major status, or stat stages. */
class FBattleRestoringMoveValidation
{
public:
	/**
	 * Checks RestSleep, CureMajorStatus, and ResetStatStages effects and the
	 * RequiresPreviousEffect, ScalesWithWeather, and DoubledInSun flags. A move that uses none
	 * of them is valid. All of them belong on Status moves, except a ResetStatStages on the
	 * target of a damaging move (Clear Smog).
	 */
	[[nodiscard]] static bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
};

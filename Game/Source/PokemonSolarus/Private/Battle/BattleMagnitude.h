#pragma once

#include "Battle/BattleIdentifiers.h"

/** Magnitude (Gen VII): one 0-99 roll per use picks the power. */
namespace BattleMagnitude
{
	inline constexpr uint32 MinimumRoll = 0;
	inline constexpr uint32 MaximumRoll = 99;
	/** Mean power over every roll, for estimates made without one. */
	inline constexpr int32 AveragePower = 71;

	/** Rule purpose of the roll. */
	[[nodiscard]] FDefinitionId GetRollPurpose();

	/** Power of Magnitude 4 through 10 for one roll, or 0 for a roll above MaximumRoll. */
	[[nodiscard]] int32 GetPower(uint32 Roll);
}

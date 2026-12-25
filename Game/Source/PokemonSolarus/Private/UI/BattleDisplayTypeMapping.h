#pragma once

#include "Battle/BattleDefinitions.h"
#include "UI/BattleMoveSelectorState.h"

/** Maps a battle type to its display counterparts. */
namespace BattleDisplayTypeMapping
{
	/** The Blueprint-safe display type; false, with None, for a value that is no type. */
	[[nodiscard]] bool TryMapType(EPokemonType Type, EBattleMoveDisplayType& OutType);

	/** The type's name in the species rows and badge map, or None for a value that is no type. */
	[[nodiscard]] FName GetTypeName(EPokemonType Type);
}

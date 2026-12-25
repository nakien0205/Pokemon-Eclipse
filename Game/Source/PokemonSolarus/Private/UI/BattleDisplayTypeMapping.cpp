#include "BattleDisplayTypeMapping.h"

bool BattleDisplayTypeMapping::TryMapType(
	const EPokemonType Type,
	EBattleMoveDisplayType& OutType)
{
	switch (Type)
	{
	case EPokemonType::Normal: OutType = EBattleMoveDisplayType::Normal; return true;
	case EPokemonType::Fire: OutType = EBattleMoveDisplayType::Fire; return true;
	case EPokemonType::Water: OutType = EBattleMoveDisplayType::Water; return true;
	case EPokemonType::Electric: OutType = EBattleMoveDisplayType::Electric; return true;
	case EPokemonType::Grass: OutType = EBattleMoveDisplayType::Grass; return true;
	case EPokemonType::Ice: OutType = EBattleMoveDisplayType::Ice; return true;
	case EPokemonType::Fighting: OutType = EBattleMoveDisplayType::Fighting; return true;
	case EPokemonType::Poison: OutType = EBattleMoveDisplayType::Poison; return true;
	case EPokemonType::Ground: OutType = EBattleMoveDisplayType::Ground; return true;
	case EPokemonType::Flying: OutType = EBattleMoveDisplayType::Flying; return true;
	case EPokemonType::Psychic: OutType = EBattleMoveDisplayType::Psychic; return true;
	case EPokemonType::Bug: OutType = EBattleMoveDisplayType::Bug; return true;
	case EPokemonType::Rock: OutType = EBattleMoveDisplayType::Rock; return true;
	case EPokemonType::Ghost: OutType = EBattleMoveDisplayType::Ghost; return true;
	case EPokemonType::Dragon: OutType = EBattleMoveDisplayType::Dragon; return true;
	case EPokemonType::Dark: OutType = EBattleMoveDisplayType::Dark; return true;
	case EPokemonType::Steel: OutType = EBattleMoveDisplayType::Steel; return true;
	case EPokemonType::Fairy: OutType = EBattleMoveDisplayType::Fairy; return true;
	default: OutType = EBattleMoveDisplayType::None; return false;
	}
}

FName BattleDisplayTypeMapping::GetTypeName(const EPokemonType Type)
{
	EBattleMoveDisplayType DisplayType = EBattleMoveDisplayType::None;
	return TryMapType(Type, DisplayType)
		? FName(StaticEnum<EBattleMoveDisplayType>()->GetNameStringByValue(
			static_cast<int64>(DisplayType)))
		: NAME_None;
}

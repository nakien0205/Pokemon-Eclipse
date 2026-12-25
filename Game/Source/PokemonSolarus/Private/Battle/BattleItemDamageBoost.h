#pragma once

#include "Battle/BattleAbilityItemContracts.h"
#include "Battle/BattleIdentifiers.h"
#include "Battle/BattleMoveCategory.h"
#include "Battle/BattleTypeChart.h"

/**
 * One held item that does nothing but raise its holder's damage (Gen VII values). Its row
 * says which moves it raises and where in the damage formula the raise applies.
 */
struct FBattleItemDamageBoost
{
	FItemId ItemId;
	/** The move type it raises, or Invalid for every type. */
	EPokemonType MoveType = EPokemonType::Invalid;
	/** The move category it raises, or Invalid for physical and special moves alike. */
	EBattleMoveCategory MoveCategory = EBattleMoveCategory::Invalid;
	/** Whether the hit must be super effective. */
	bool bSuperEffectiveOnly = false;
	/** Power (the move's base power) or FinalDamage. */
	EBattleAbilityItemHookPoint HookPoint = EBattleAbilityItemHookPoint::Power;
	int32 ModifierQ12 = 4096;
};

/** The hit a damage-boost item is asked about. */
struct FBattleItemDamageBoostFacts
{
	/** Invalid for typeless damage (Struggle). */
	EPokemonType MoveType = EPokemonType::Invalid;
	EBattleMoveCategory MoveCategory = EBattleMoveCategory::Invalid;
	FBattleTypeEffectiveness TypeEffectiveness{1, 1};
	bool bSuppressed = false;
};

/** The table of damage-boost items and the pure rule that reads it. */
class FBattleItemDamageBoosts
{
public:
	/** Every damage-boost item, in a stable order. */
	[[nodiscard]] static TConstArrayView<FBattleItemDamageBoost> GetAll();
	/** The item's row, or null when it is not a damage-boost item. */
	[[nodiscard]] static const FBattleItemDamageBoost* Find(const FItemId& ItemId);
	/** Whether the item raises this hit. */
	[[nodiscard]] static bool Applies(
		const FBattleItemDamageBoost& Boost, const FBattleItemDamageBoostFacts& Facts);
};

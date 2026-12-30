#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

struct FBattleBattlerState;

/** Decoded contents of Condition.Stockpile stored in a volatile's LayerCount. */
struct FBattleStockpileCount
{
	/** Number of stockpiled charges (0 through 3). */
	int32 Layers = 0;
	/** Defense stage boosts actually gained from Stockpile (0 through 3). */
	int32 DefenseRaises = 0;
	/** Special Defense stage boosts actually gained from Stockpile (0 through 3). */
	int32 SpecialDefenseRaises = 0;

	bool operator==(const FBattleStockpileCount& Other) const
	{
		return Layers == Other.Layers
			&& DefenseRaises == Other.DefenseRaises
			&& SpecialDefenseRaises == Other.SpecialDefenseRaises;
	}
};

/**
 * Pure Gen VII rules for Stockpile, Spit Up, and Swallow.
 * Stockpile lives as the volatile Condition.Stockpile with (Layers, DefenseRaises,
 * SpecialDefenseRaises) packed into LayerCount so replays serialize it without schema changes.
 */
class FBattleStockpileRules
{
public:
	static constexpr int32 MaximumLayers = 3;

	/** Whether Baton Pass carries Stockpile. Owner decision: it does not. */
	[[nodiscard]] static bool DoesBatonPassCarry() { return false; }

	/** Returns the canonical volatile identifier for Stockpile. */
	[[nodiscard]] static FConditionId GetConditionId();

	/** Packs layers and remembered boosts (each 0..3) into a non-negative LayerCount (0..63). */
	[[nodiscard]] static int32 Encode(const FBattleStockpileCount& Count);

	/** Unpacks a LayerCount produced by Encode into layers and remembered boosts. */
	[[nodiscard]] static FBattleStockpileCount Decode(int32 EncodedLayerCount);

	/** Reads the battler's current Stockpile count, or zeroes when Condition.Stockpile is absent. */
	[[nodiscard]] static FBattleStockpileCount Read(const FBattleBattlerState& Battler);

	/** Returns the battler's current Stockpile layer count (0 through 3). */
	[[nodiscard]] static int32 GetLayers(const FBattleBattlerState& Battler);

	/** Spit Up base power for the given layer count: 0, 100, 200, or 300. */
	[[nodiscard]] static int32 GetSpitUpPower(int32 Layers);

	/**
	 * Swallow heal amount for the given layer count and maximum HP (Gen VII round half down):
	 * 1 -> Q12 1024 (1/4), 2 -> Q12 2048 (1/2), 3 -> MaxHP; minimum 1.
	 */
	[[nodiscard]] static int32 GetSwallowHealAmount(int32 Layers, int32 MaximumHP);
};

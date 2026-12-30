#include "BattleStockpile.h"

#include "BattleState.h"

namespace BattleStockpilePrivate
{
	constexpr int32 DefenseShift = 4;
	constexpr int32 SpecialDefenseShift = 16;

	const FBattleConditionState* FindStockpile(const FBattleBattlerState& Battler)
	{
		const FConditionId StockpileId = FBattleStockpileRules::GetConditionId();
		return Battler.Volatiles.FindByPredicate(
			[StockpileId](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == StockpileId;
			});
	}

	int32 RoundHalfDownQ12(const int32 MaximumHP, const int32 FactorQ12)
	{
		const int64 Scaled = static_cast<int64>(MaximumHP) * FactorQ12;
		return static_cast<int32>(FMath::Max<int64>(1, (Scaled + 2047) / 4096));
	}
}

FConditionId FBattleStockpileRules::GetConditionId()
{
	FConditionId Id;
	const bool bValid = FConditionId::TryCreate(FName(TEXT("Condition.Stockpile")), Id);
	check(bValid);
	return Id;
}

int32 FBattleStockpileRules::Encode(const FBattleStockpileCount& Count)
{
	const int32 ClampedLayers = FMath::Clamp(Count.Layers, 0, MaximumLayers);
	const int32 ClampedDef = FMath::Clamp(Count.DefenseRaises, 0, MaximumLayers);
	const int32 ClampedSpD = FMath::Clamp(Count.SpecialDefenseRaises, 0, MaximumLayers);
	return ClampedLayers
		+ ClampedDef * BattleStockpilePrivate::DefenseShift
		+ ClampedSpD * BattleStockpilePrivate::SpecialDefenseShift;
}

FBattleStockpileCount FBattleStockpileRules::Decode(const int32 EncodedLayerCount)
{
	const int32 Safe = FMath::Clamp(EncodedLayerCount, 0, 63);
	FBattleStockpileCount Result;
	Result.Layers = Safe % BattleStockpilePrivate::DefenseShift;
	Result.DefenseRaises = (Safe / BattleStockpilePrivate::DefenseShift) % BattleStockpilePrivate::DefenseShift;
	Result.SpecialDefenseRaises = Safe / BattleStockpilePrivate::SpecialDefenseShift;
	return Result;
}

FBattleStockpileCount FBattleStockpileRules::Read(const FBattleBattlerState& Battler)
{
	const FBattleConditionState* State = BattleStockpilePrivate::FindStockpile(Battler);
	return State != nullptr ? Decode(State->LayerCount) : FBattleStockpileCount();
}

int32 FBattleStockpileRules::GetLayers(const FBattleBattlerState& Battler)
{
	return Read(Battler).Layers;
}

int32 FBattleStockpileRules::GetSpitUpPower(const int32 Layers)
{
	return Layers >= 1 && Layers <= MaximumLayers ? Layers * 100 : 0;
}

int32 FBattleStockpileRules::GetSwallowHealAmount(const int32 Layers, const int32 MaximumHP)
{
	if (MaximumHP <= 0 || Layers < 1 || Layers > MaximumLayers)
	{
		return 0;
	}
	if (Layers == 1)
	{
		return BattleStockpilePrivate::RoundHalfDownQ12(MaximumHP, 1024);
	}
	if (Layers == 2)
	{
		return BattleStockpilePrivate::RoundHalfDownQ12(MaximumHP, 2048);
	}
	return MaximumHP;
}

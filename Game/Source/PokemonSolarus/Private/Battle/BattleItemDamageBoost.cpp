#include "BattleItemDamageBoost.h"

namespace BattleItemDamageBoostPrivate
{
	constexpr int32 OnePointTwoQ12 = 4915;
	constexpr int32 OnePointOneQ12 = 4505;

	FItemId MakeItemId(const TCHAR* Name)
	{
		FItemId Result;
		const bool bCreated = FItemId::TryCreate(FName(Name), Result);
		check(bCreated);
		return Result;
	}

	FBattleItemDamageBoost TypeBoost(const TCHAR* Name, const EPokemonType Type)
	{
		return {MakeItemId(Name), Type, EBattleMoveCategory::Invalid, false,
			EBattleAbilityItemHookPoint::Power, OnePointTwoQ12};
	}

	FBattleItemDamageBoost CategoryBoost(const TCHAR* Name, const EBattleMoveCategory Category)
	{
		return {MakeItemId(Name), EPokemonType::Invalid, Category, false,
			EBattleAbilityItemHookPoint::Power, OnePointOneQ12};
	}

	TArray<FBattleItemDamageBoost> BuildAll()
	{
		return {
			// Type-enhancing held items. Gen VII has none for Fairy except the Pixie Plate.
			TypeBoost(TEXT("Item.SilkScarf"), EPokemonType::Normal),
			TypeBoost(TEXT("Item.Charcoal"), EPokemonType::Fire),
			TypeBoost(TEXT("Item.MysticWater"), EPokemonType::Water),
			TypeBoost(TEXT("Item.Magnet"), EPokemonType::Electric),
			TypeBoost(TEXT("Item.MiracleSeed"), EPokemonType::Grass),
			TypeBoost(TEXT("Item.NeverMeltIce"), EPokemonType::Ice),
			TypeBoost(TEXT("Item.BlackBelt"), EPokemonType::Fighting),
			TypeBoost(TEXT("Item.PoisonBarb"), EPokemonType::Poison),
			TypeBoost(TEXT("Item.SoftSand"), EPokemonType::Ground),
			TypeBoost(TEXT("Item.SharpBeak"), EPokemonType::Flying),
			TypeBoost(TEXT("Item.TwistedSpoon"), EPokemonType::Psychic),
			TypeBoost(TEXT("Item.SilverPowder"), EPokemonType::Bug),
			TypeBoost(TEXT("Item.HardStone"), EPokemonType::Rock),
			TypeBoost(TEXT("Item.SpellTag"), EPokemonType::Ghost),
			TypeBoost(TEXT("Item.DragonFang"), EPokemonType::Dragon),
			TypeBoost(TEXT("Item.BlackGlasses"), EPokemonType::Dark),
			TypeBoost(TEXT("Item.MetalCoat"), EPokemonType::Steel),
			// Plates.
			TypeBoost(TEXT("Item.FlamePlate"), EPokemonType::Fire),
			TypeBoost(TEXT("Item.SplashPlate"), EPokemonType::Water),
			TypeBoost(TEXT("Item.ZapPlate"), EPokemonType::Electric),
			TypeBoost(TEXT("Item.MeadowPlate"), EPokemonType::Grass),
			TypeBoost(TEXT("Item.IciclePlate"), EPokemonType::Ice),
			TypeBoost(TEXT("Item.FistPlate"), EPokemonType::Fighting),
			TypeBoost(TEXT("Item.ToxicPlate"), EPokemonType::Poison),
			TypeBoost(TEXT("Item.EarthPlate"), EPokemonType::Ground),
			TypeBoost(TEXT("Item.SkyPlate"), EPokemonType::Flying),
			TypeBoost(TEXT("Item.MindPlate"), EPokemonType::Psychic),
			TypeBoost(TEXT("Item.InsectPlate"), EPokemonType::Bug),
			TypeBoost(TEXT("Item.StonePlate"), EPokemonType::Rock),
			TypeBoost(TEXT("Item.SpookyPlate"), EPokemonType::Ghost),
			TypeBoost(TEXT("Item.DracoPlate"), EPokemonType::Dragon),
			TypeBoost(TEXT("Item.DreadPlate"), EPokemonType::Dark),
			TypeBoost(TEXT("Item.IronPlate"), EPokemonType::Steel),
			TypeBoost(TEXT("Item.PixiePlate"), EPokemonType::Fairy),
			// Incenses.
			TypeBoost(TEXT("Item.SeaIncense"), EPokemonType::Water),
			TypeBoost(TEXT("Item.WaveIncense"), EPokemonType::Water),
			TypeBoost(TEXT("Item.RoseIncense"), EPokemonType::Grass),
			TypeBoost(TEXT("Item.OddIncense"), EPokemonType::Psychic),
			TypeBoost(TEXT("Item.RockIncense"), EPokemonType::Rock),
			// Items for any type.
			CategoryBoost(TEXT("Item.MuscleBand"), EBattleMoveCategory::Physical),
			CategoryBoost(TEXT("Item.WiseGlasses"), EBattleMoveCategory::Special),
			{MakeItemId(TEXT("Item.ExpertBelt")), EPokemonType::Invalid, EBattleMoveCategory::Invalid,
				true, EBattleAbilityItemHookPoint::FinalDamage, OnePointTwoQ12},
		};
	}
}

TConstArrayView<FBattleItemDamageBoost> FBattleItemDamageBoosts::GetAll()
{
	static const TArray<FBattleItemDamageBoost> All = BattleItemDamageBoostPrivate::BuildAll();
	return All;
}

const FBattleItemDamageBoost* FBattleItemDamageBoosts::Find(const FItemId& ItemId)
{
	return GetAll().FindByPredicate([&ItemId](const FBattleItemDamageBoost& Boost)
		{
			return Boost.ItemId == ItemId;
		});
}

bool FBattleItemDamageBoosts::Applies(
	const FBattleItemDamageBoost& Boost, const FBattleItemDamageBoostFacts& Facts)
{
	if (Facts.bSuppressed
		|| (Facts.MoveCategory != EBattleMoveCategory::Physical
			&& Facts.MoveCategory != EBattleMoveCategory::Special))
	{
		return false;
	}
	return (Boost.MoveType == EPokemonType::Invalid || Boost.MoveType == Facts.MoveType)
		&& (Boost.MoveCategory == EBattleMoveCategory::Invalid
			|| Boost.MoveCategory == Facts.MoveCategory)
		&& (!Boost.bSuperEffectiveOnly
			|| Facts.TypeEffectiveness.Numerator > Facts.TypeEffectiveness.Denominator);
}

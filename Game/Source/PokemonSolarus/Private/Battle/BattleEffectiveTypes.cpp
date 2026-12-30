#include "BattleEffectiveTypes.h"

#include "Battle/BattleSnapshot.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "BattleTypeLoss.h"

namespace BattleEffectiveTypesPrivate
{
	/** Takes one type away; the other type, if any, becomes the only one. */
	void RemoveType(const EPokemonType Type, FBattleEffectiveTypes& InOutTypes)
	{
		if (InOutTypes.PrimaryType == Type)
		{
			InOutTypes.PrimaryType = InOutTypes.SecondaryType;
			InOutTypes.SecondaryType = EPokemonType::Invalid;
		}
		else if (InOutTypes.SecondaryType == Type)
		{
			InOutTypes.SecondaryType = EPokemonType::Invalid;
		}
	}
}

bool FBattleEffectiveTypes::TryGetEffectiveness(
	const FBattleTypeChart& TypeChart,
	const EPokemonType AttackingType,
	FBattleTypeEffectiveness& OutEffectiveness) const
{
	if (PrimaryType == EPokemonType::Invalid && SecondaryType == EPokemonType::Invalid)
	{
		OutEffectiveness = {1, 1};
		return TypeChart.IsValid() && FBattleTypeChart::IsKnownType(AttackingType);
	}
	return SecondaryType == EPokemonType::Invalid
		? TypeChart.TryGetEffectiveness(AttackingType, PrimaryType, OutEffectiveness)
		: TypeChart.TryGetDualEffectiveness(
			AttackingType, PrimaryType, SecondaryType, OutEffectiveness);
}

FBattleEffectiveTypes FBattleEffectiveTypes::Resolve(
	const FBattleSpeciesFormDefinition& Species,
	const FBattleBattlerState& Battler)
{
	using namespace BattleEffectiveTypesPrivate;
	FBattleEffectiveTypes Types;
	if (Battler.OverriddenTypes.IsSet())
	{
		Types.PrimaryType = Battler.OverriddenTypes->PrimaryType;
		Types.SecondaryType = Battler.OverriddenTypes->SecondaryType;
	}
	else
	{
		Types.PrimaryType = Species.PrimaryType;
		Types.SecondaryType = Species.SecondaryType;
	}
	const bool bLostFire = Types.Has(EPokemonType::Fire) && BattleTypeLoss::HasBurnedUp(Battler);
	if (bLostFire)
	{
		RemoveType(EPokemonType::Fire, Types);
	}
	const bool bRoosting = Types.Has(EPokemonType::Flying)
		&& Battler.Volatiles.ContainsByPredicate(
			[](const FBattleConditionState& Condition)
			{
				return Condition.ConditionId == FBattleVolatileRules::GetRoostId();
			});
	if (bRoosting)
	{
		RemoveType(EPokemonType::Flying, Types);
		if (Types.PrimaryType == EPokemonType::Invalid && !bLostFire)
		{
			Types.PrimaryType = EPokemonType::Normal;
		}
	}
	return Types;
}

FBattleEffectiveTypes FBattleEffectiveTypes::ResolveObserved(
	const FBattleSpeciesFormDefinition& Species,
	const FBattleObservedBattler& Battler)
{
	FBattleEffectiveTypes Types;
	Types.PrimaryType = Species.PrimaryType;
	Types.SecondaryType = Species.SecondaryType;
	if (Battler.CurrentTypes.IsSet())
	{
		Types.PrimaryType = Battler.CurrentTypes.GetValue().PrimaryType;
		Types.SecondaryType = Battler.CurrentTypes.GetValue().SecondaryType;
	}
	return Types;
}

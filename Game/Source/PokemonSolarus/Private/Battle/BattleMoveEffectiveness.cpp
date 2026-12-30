#include "BattleMoveEffectiveness.h"

#include "BattleDamageRuleFlags.h"

namespace BattleMoveEffectivenessPrivate
{
	bool TryResolvePart(
		const FBattleTypeChart& TypeChart,
		const FBattleMoveDefinition& Move,
		const EPokemonType DefendingType,
		FBattleTypeEffectiveness& OutEffectiveness)
	{
		if (DefendingType == EPokemonType::Water
			&& BattleDamageRuleFlags::HasDamageFlag(
				Move, EBattleMoveEffectFlags::SuperEffectiveAgainstWater))
		{
			OutEffectiveness = {2, 1};
			return true;
		}
		return TypeChart.TryGetEffectiveness(Move.Type, DefendingType, OutEffectiveness);
	}
}

bool BattleMoveEffectiveness::TryResolve(
	const FBattleTypeChart& TypeChart,
	const FBattleMoveDefinition& Move,
	const FFacts& Facts,
	FBattleTypeEffectiveness& OutEffectiveness)
{
	using namespace BattleMoveEffectivenessPrivate;
	OutEffectiveness = {1, 1};
	if (!TypeChart.IsValid() || !FBattleTypeChart::IsKnownType(Move.Type)
		|| (Facts.PrimaryType != EPokemonType::Invalid && Facts.PrimaryType == Facts.SecondaryType))
	{
		return false;
	}
	if (Move.Type == EPokemonType::Ground && Facts.bVolatileMakesAirborne && !Facts.bForcedToGround)
	{
		OutEffectiveness = {0, 1};
		return true;
	}
	for (const EPokemonType Type : {Facts.PrimaryType, Facts.SecondaryType})
	{
		if (Type == EPokemonType::Invalid
			|| (Type == EPokemonType::Ghost && Facts.bIgnoresGhostPart)
			|| (Type == EPokemonType::Dark && Facts.bIgnoresDarkPart
				&& Move.Type == EPokemonType::Psychic)
			|| (Type == EPokemonType::Flying && Facts.bForcedToGround
				&& Move.Type == EPokemonType::Ground))
		{
			continue;
		}
		FBattleTypeEffectiveness Part;
		if (!TryResolvePart(TypeChart, Move, Type, Part))
		{
			return false;
		}
		OutEffectiveness.Numerator *= Part.Numerator;
		OutEffectiveness.Denominator *= Part.Denominator;
	}
	if (OutEffectiveness.IsImmune())
	{
		OutEffectiveness = {0, 1};
		return true;
	}
	const int32 Divisor = FMath::GreatestCommonDivisor(
		OutEffectiveness.Numerator, OutEffectiveness.Denominator);
	OutEffectiveness.Numerator /= Divisor;
	OutEffectiveness.Denominator /= Divisor;
	return true;
}

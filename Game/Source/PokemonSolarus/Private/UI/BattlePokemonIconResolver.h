#pragma once

#include "CoreMinimal.h"

class UTexture2D;

/** Private presentation helper shared by Battle party-card widgets. */
namespace BattlePokemonIconResolver
{
	[[nodiscard]] UTexture2D* ResolvePokemonIcon(FName SpeciesFormId);
}

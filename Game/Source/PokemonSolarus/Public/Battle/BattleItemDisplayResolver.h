#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

/** Battle Bag categories visible in the current playable Wild battle. */
enum class EBattleBagCategory : uint8
{
	Medicine = 0,
	BattleItems = 1,
	Berries = 2,
	PokeBalls = 3
};

/** Display-only item facts copied from cooked presentation data. */
struct POKEMONSOLARUS_API FBattleItemDisplayFacts
{
	FItemId ItemId;
	EBattleBagCategory Category = EBattleBagCategory::Medicine;
	FText DisplayName;
	FText Description;

	[[nodiscard]] bool IsValid() const
	{
		return ItemId.IsValid()
			&& !DisplayName.IsEmptyOrWhitespace()
			&& !Description.IsEmptyOrWhitespace();
	}
};

/** Immutable item-presentation lookup owned by the runtime composition root. */
class POKEMONSOLARUS_API IBattleItemDisplayResolver
{
public:
	virtual ~IBattleItemDisplayResolver() = default;

	[[nodiscard]] virtual bool TryResolveItem(
		FItemId ItemId,
		FBattleItemDisplayFacts& OutFacts) const = 0;
};

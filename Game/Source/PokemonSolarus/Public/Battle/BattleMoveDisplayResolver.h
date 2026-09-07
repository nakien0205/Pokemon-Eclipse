#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleSetup.h"

/** Localized text copied out of cooked presentation data. */
struct POKEMONSOLARUS_API FBattleMovePresentationText
{
	FText DisplayName;
	FText ShortDescription;

	[[nodiscard]] bool IsValid() const
	{
		return !DisplayName.IsEmpty() && !ShortDescription.IsEmpty();
	}
};

/** Bounded immutable facts used by the Step 1 selector and Move Details. */
struct POKEMONSOLARUS_API FBattleOrdinaryMoveDisplayFacts
{
	FMoveId MoveId;
	EPokemonType Type = EPokemonType::Invalid;
	EBattleMoveCategory Category = EBattleMoveCategory::Invalid;
	int32 Power = 0;
	int32 BasePP = 0;
	bool bAlwaysHits = false;
	int32 Accuracy = 0;
	FBattleMovePresentationText Text;
};

/** Immutable lookup derived from one exact Battle catalog and cooked text source. */
class POKEMONSOLARUS_API IBattleMoveDisplayResolver
{
public:
	virtual ~IBattleMoveDisplayResolver() = default;

	/** Returns the exact catalog identity from which ordinary facts were copied. */
	[[nodiscard]] virtual FBattleSnapshotReference GetCatalogReference() const = 0;

	/** Resolves one ordinary catalog move without exposing its mechanics definition. */
	[[nodiscard]] virtual bool TryResolveOrdinaryMove(
		FMoveId MoveId,
		FBattleOrdinaryMoveDisplayFacts& OutFacts) const = 0;

	/** Resolves only the separately authored localized text for built-in Struggle. */
	[[nodiscard]] virtual bool TryResolveStruggle(
		FBattleMovePresentationText& OutText) const = 0;
};

#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleMoveDisplayResolver.h"
#include "Battle/BattleSelectionError.h"

/** Atomically created gameplay and presentation dependencies for one local Battle. */
struct POKEMONSOLARUS_API FBattleRuntimeBundle
{
	TUniquePtr<FBattleEngine> Engine;
	FTrainerId LocalTrainerId;
	TSharedPtr<const IBattleDisplayNameResolver> DisplayNames;
	TSharedPtr<const IBattleMoveDisplayResolver> MoveDisplays;

	/** Returns whether every required runtime dependency is present. */
	[[nodiscard]] bool IsValid() const
	{
		return Engine.IsValid()
			&& LocalTrainerId.IsValid()
			&& DisplayNames.IsValid()
			&& MoveDisplays.IsValid();
	}

	/** Clears every dependency after a failed or ended initialization. */
	void Reset()
	{
		Engine.Reset();
		LocalTrainerId = FTrainerId();
		DisplayNames.Reset();
		MoveDisplays.Reset();
	}
};

/** Injected source of a fully validated local Battle runtime. */
class POKEMONSOLARUS_API IBattleRuntimeSource
{
public:
	virtual ~IBattleRuntimeSource() = default;

	/** Creates the approved initial Battle atomically or returns a diagnostic. */
	[[nodiscard]] virtual bool TryCreateInitialBattle(
		FBattleRuntimeBundle& OutBundle,
		FBattleSelectionError& OutError) const = 0;
};

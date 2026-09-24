#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleRuntimeSource.h"
#include "Battle/BattleDebugNextBattleSelection.h"

class UDataTable;

/** Data-driven composition root for the approved initial local Battle. */
class FBattleDataTableRuntimeSource final : public IBattleRuntimeSource
{
public:
	/** Stores the soft reference used to load the runtime scenario on demand. */
	explicit FBattleDataTableRuntimeSource(
		TSoftObjectPtr<UDataTable> InRuntimeTable,
		TOptional<FBattleDebugNextBattleSelection> InDebugSelection = {});

	virtual bool TryCreateInitialBattle(
		FBattleRuntimeBundle& OutBundle,
		FBattleSelectionError& OutError) const override;

	/** Transitional native overload retained for older focused fixtures. */
	[[nodiscard]] bool TryCreateInitialBattle(
		FBattleRuntimeBundle& OutBundle,
		FString& OutError) const;

private:
	TSoftObjectPtr<UDataTable> RuntimeTable;
	TOptional<FBattleDebugNextBattleSelection> DebugSelection;
};

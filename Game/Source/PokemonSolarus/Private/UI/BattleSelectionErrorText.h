#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleSelectionError.h"

/** Builds the exact accepted localized Step 1 error message for one typed error. */
[[nodiscard]] bool TryBuildBattleSelectionErrorText(
	const FBattleSelectionError& Error,
	FText& OutText);

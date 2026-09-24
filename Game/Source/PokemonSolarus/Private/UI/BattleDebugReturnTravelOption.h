#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleSetupTypes.h"
#include "Kismet/GameplayStatics.h"

/** Marks a Battle map visit started by the next-Battle debug menu. */
namespace BattleDebugReturnTravelOption
{
	inline constexpr TCHAR Key[] = TEXT("SolarusDebugBattle");
	inline constexpr TCHAR Value[] = TEXT("SolarusDebugBattle=1");

	inline bool ShouldOfferReturn(
		const EBattleOutcome Outcome, const FString& TravelOptions)
	{
		return (Outcome == EBattleOutcome::Victory
				|| Outcome == EBattleOutcome::Defeat)
			&& UGameplayStatics::HasOption(TravelOptions, Key);
	}
}

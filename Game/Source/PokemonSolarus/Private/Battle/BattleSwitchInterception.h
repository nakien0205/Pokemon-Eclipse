#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

struct FBattleActionOrderCandidate;
struct FBattleLockedActionState;

/** Pursuit: places a marked move directly in front of the first opposing battler's chosen switch. */
class FBattleSwitchInterception
{
public:
	/**
	 * Moves every candidate marked bInterceptsSwitch in front of the first voluntary Switch by an
	 * opposing battler, aims it at that battler, and keeps the order of several such candidates.
	 * The input is the sorted queue with its ties settled; without a mark or an opposing switch it
	 * stays unchanged. Makes no draw. False when a candidate cannot be aimed.
	 */
	[[nodiscard]] static bool TryApply(TArray<FBattleActionOrderCandidate>& InOutOrdered);

	/** Whether the battler chose a switch this turn that has not started yet. */
	[[nodiscard]] static bool IsSwitchingOut(
		TConstArrayView<FBattleLockedActionState> LockedActions,
		FBattlerId BattlerId);
};

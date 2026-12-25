#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleTargeting.h"

class FBattleEngineState;
struct FBattleReceivedHit;

/** Counter and Mirror Coat aim at the slot of the opponent whose hit they return. */
class FBattleReturnDamageTarget
{
public:
	/** The last hit of the returned category that an opponent landed on the user this turn. */
	[[nodiscard]] static bool TryFindReturnedHit(
		const FBattleEngineState& State,
		const FBattleMoveDefinition& Move,
		FBattlerId UserId,
		FBattleReceivedHit& OutHit);

	/**
	 * Proposes the living battler that stands in the attacker's slot now, which may be a
	 * replacement. Adds nothing for other moves, without a hit, for an empty slot, or when another
	 * redirection (Follow Me) already won.
	 */
	static void ProposeAttacker(
		const FBattleEngineState& State,
		const FBattleMoveDefinition* Move,
		FBattlerId UserId,
		TArray<FBattleTargetRedirectionProposal>& InOutProposals);

	/** Whether the resolved target is one the hit may be returned to: its slot, or a redirector. */
	[[nodiscard]] static bool IsReturnTarget(
		const FBattleEngineState& State,
		const FBattleReceivedHit& Hit,
		const FBattleBattlerTarget& Target);
};
